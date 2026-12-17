#include "backend.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

namespace {

constexpr int kMaximumHistory = 50;
constexpr int kTimerIntervalMs = 200;

QString defaultStateDirectory() {
    const QString base = qEnvironmentVariable(
        "XDG_STATE_HOME", QDir::homePath() + "/.local/state");
    return base + "/pomo";
}

bool sendDesktopNotification(const QString &title, const QString &body) {
    if (!QDBusConnection::sessionBus().isConnected())
        return false;
    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("Notify"));
    message << QStringLiteral("Pomo") << 0u << QStringLiteral("pomo") << title << body
            << QStringList() << QVariantMap() << 5000;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 1500);
    return reply.type() != QDBusMessage::ErrorMessage;
}

int readInt(const QJsonObject &object, const char *key, int fallback) {
    const QJsonValue value = object.value(QLatin1String(key));
    return value.isDouble() ? value.toInt(fallback) : fallback;
}

} // namespace

Backend::Backend(const QString &stateDirectory, QObject *parent, Notifier notifier)
    : QObject(parent),
      m_stateDirectory(stateDirectory.isEmpty() ? defaultStateDirectory() : stateDirectory),
      m_statePath(m_stateDirectory + "/state.json"),
      m_notifier(std::move(notifier)) {
    if (!m_notifier)
        m_notifier = sendDesktopNotification;

    m_timer.setInterval(kTimerIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &Backend::tick);
    m_noticeTimer.setSingleShot(true);
    m_noticeTimer.setInterval(6000);
    connect(&m_noticeTimer, &QTimer::timeout, this, &Backend::dismissNotice);

    m_completedDate = QDate::currentDate();
    loadState();
    m_mode = Focus;
    m_totalMs = modeDurationMs(Focus);
    m_remainingMs = m_totalMs;
}

Backend::~Backend() = default;

int Backend::clampMinutes(int value) {
    return qBound(1, value, 90);
}

qint64 Backend::modeDurationMs(int mode) const {
    switch (mode) {
    case ShortBreak: return qint64(m_shortBreakMinutes) * 60000;
    case LongBreak: return qint64(m_longBreakMinutes) * 60000;
    default: return qint64(m_focusMinutes) * 60000;
    }
}

void Backend::startPause() {
    dismissNotice();
    if (m_running) {
        // Apply the time since the last tick before stopping so a pause never
        // gives back a fraction of a second.
        tick();
        if (m_running) {
            m_running = false;
            m_timer.stop();
            m_clock.invalidate();
            emit changed();
        }
        return;
    }
    if (m_remainingMs <= 0)
        m_remainingMs = m_totalMs;
    m_running = true;
    m_clock.start();
    m_timer.start();
    emit changed();
}

void Backend::tick() {
    if (!m_running)
        return;
    const qint64 elapsed = m_clock.isValid() ? m_clock.restart() : 0;
    advanceMs(elapsed);
}

void Backend::advanceMs(qint64 ms) {
    if (!m_running || ms <= 0)
        return;
    if (ms >= m_remainingMs) {
        finishPhase();
        return;
    }
    m_remainingMs -= ms;
    emit changed();
}

void Backend::finishPhase() {
    const bool wasFocus = m_mode == Focus;
    m_running = false;
    m_timer.stop();
    m_clock.invalidate();

    if (wasFocus) {
        const QDate today = QDate::currentDate();
        if (m_completedDate != today) {
            m_completedDate = today;
            m_completedFocus = 0;
        }
        ++m_completedFocus;
        ++m_round;
        const int next = m_round >= m_rounds ? LongBreak : ShortBreak;
        goToMode(next);
        ++m_completions;

        const bool saved = saveState();
        const bool notified = m_notifier(
            tr("Focus complete"),
            next == LongBreak ? tr("Time for a long break.") : tr("Time for a short break."));
        if (!saved)
            setNotice(QStringLiteral("stateSaveFailed"), true);
        else if (!notified)
            setNotice(QStringLiteral("notifyUnavailable"), true);
        else
            setNotice(QStringLiteral("focusComplete"));
    } else {
        if (m_mode == LongBreak)
            m_round = 0;
        goToMode(Focus);
        ++m_completions;

        const bool notified = m_notifier(tr("Break over"), tr("Ready to focus again."));
        if (!notified)
            setNotice(QStringLiteral("notifyUnavailable"), true);
        else
            setNotice(QStringLiteral("breakComplete"));
    }

    emit completed();
    emit changed();
}

void Backend::goToMode(int nextMode) {
    m_mode = nextMode;
    m_totalMs = modeDurationMs(nextMode);
    m_remainingMs = m_totalMs;
}

void Backend::reset() {
    if (m_remainingMs == m_totalMs && !m_running) {
        dismissNotice();
        return;
    }
    pushUndo();
    m_running = false;
    m_timer.stop();
    m_clock.invalidate();
    m_remainingMs = m_totalMs;
    dismissNotice();
    emit changed();
}

void Backend::skip() {
    pushUndo();
    m_running = false;
    m_timer.stop();
    m_clock.invalidate();
    if (m_mode == Focus) {
        goToMode(ShortBreak);
    } else {
        if (m_mode == LongBreak)
            m_round = 0;
        goToMode(Focus);
    }
    dismissNotice();
    emit changed();
}

void Backend::setMode(int mode) {
    if (mode < Focus || mode > LongBreak || mode == m_mode)
        return;
    pushUndo();
    m_running = false;
    m_timer.stop();
    m_clock.invalidate();
    if (mode == Focus && m_round >= m_rounds)
        m_round = 0;
    goToMode(mode);
    dismissNotice();
    emit changed();
}

void Backend::adjustMinutes(int delta) {
    if (delta == 0)
        return;
    int *target = &m_focusMinutes;
    if (m_mode == ShortBreak)
        target = &m_shortBreakMinutes;
    else if (m_mode == LongBreak)
        target = &m_longBreakMinutes;

    const int current = *target;
    const int next = clampMinutes(current + delta);
    if (next == current)
        return;

    pushUndo();
    const qint64 difference = qint64(next - current) * 60000;
    *target = next;

    const qint64 newTotal = modeDurationMs(m_mode);
    if (m_remainingMs == m_totalMs) {
        m_totalMs = newTotal;
        m_remainingMs = newTotal;
    } else {
        m_totalMs = newTotal;
        m_remainingMs = qBound<qint64>(1000, m_remainingMs + difference, m_totalMs);
    }

    if (!saveState())
        setNotice(QStringLiteral("stateSaveFailed"), true);
    else
        setNotice(QStringLiteral("lengthChanged"));
    emit changed();
}

Backend::Snapshot Backend::snapshot() const {
    return Snapshot{m_mode, m_remainingMs, m_totalMs, m_completedFocus, m_round, m_completedDate,
                    m_focusMinutes, m_shortBreakMinutes, m_longBreakMinutes, m_rounds};
}

void Backend::applySnapshot(const Snapshot &snapshot) {
    m_running = false;
    m_timer.stop();
    m_clock.invalidate();
    m_mode = snapshot.mode;
    m_remainingMs = snapshot.remainingMs;
    m_totalMs = snapshot.totalMs;
    m_completedFocus = snapshot.completedFocus;
    m_round = snapshot.round;
    m_completedDate = snapshot.completedDate;
    m_focusMinutes = snapshot.focusMinutes;
    m_shortBreakMinutes = snapshot.shortBreakMinutes;
    m_longBreakMinutes = snapshot.longBreakMinutes;
    m_rounds = snapshot.rounds;
}

void Backend::pushUndo() {
    m_undo.append(snapshot());
    if (m_undo.size() > kMaximumHistory)
        m_undo.removeFirst();
    m_redo.clear();
}

void Backend::undo() {
    if (m_undo.isEmpty())
        return;
    m_redo.append(snapshot());
    if (m_redo.size() > kMaximumHistory)
        m_redo.removeFirst();
    applySnapshot(m_undo.takeLast());
    dismissNotice();
    if (!saveState())
        setNotice(QStringLiteral("stateSaveFailed"), true);
    emit changed();
}

void Backend::redo() {
    if (m_redo.isEmpty())
        return;
    m_undo.append(snapshot());
    if (m_undo.size() > kMaximumHistory)
        m_undo.removeFirst();
    applySnapshot(m_redo.takeLast());
    dismissNotice();
    if (!saveState())
        setNotice(QStringLiteral("stateSaveFailed"), true);
    emit changed();
}

void Backend::dismissNotice() {
    m_noticeTimer.stop();
    if (m_noticeKey.isEmpty() && !m_noticeWarning)
        return;
    m_noticeKey.clear();
    m_noticeWarning = false;
    emit noticeChanged();
}

void Backend::setNotice(const QString &key, bool warning) {
    m_noticeKey = key;
    m_noticeWarning = warning;
    m_noticeTimer.start(warning ? 9000 : 6000);
    emit noticeChanged();
}

void Backend::loadState() {
    QFile file(m_statePath);
    if (!file.exists())
        return;
    if (!file.open(QIODevice::ReadOnly)) {
        setNotice(QStringLiteral("stateLoadFailed"), true);
        return;
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        setNotice(QStringLiteral("stateLoadFailed"), true);
        return;
    }
    const QJsonObject object = document.object();
    m_focusMinutes = clampMinutes(readInt(object, "focusMinutes", m_focusMinutes));
    m_shortBreakMinutes = clampMinutes(readInt(object, "shortBreakMinutes", m_shortBreakMinutes));
    m_longBreakMinutes = clampMinutes(readInt(object, "longBreakMinutes", m_longBreakMinutes));
    m_rounds = qBound(2, readInt(object, "roundsBeforeLongBreak", m_rounds), 8);
    const QString savedDate = object.value(QLatin1String("completedDate")).toString();
    if (savedDate == QDate::currentDate().toString(Qt::ISODate))
        m_completedFocus = qMax(0, readInt(object, "completedFocus", 0));
}

bool Backend::saveState() {
    QDir directory(m_stateDirectory);
    if (!directory.exists() && !directory.mkpath(QStringLiteral(".")))
        return false;
    QSaveFile file(m_statePath);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QJsonObject object;
    object.insert(QStringLiteral("version"), 1);
    object.insert(QStringLiteral("focusMinutes"), m_focusMinutes);
    object.insert(QStringLiteral("shortBreakMinutes"), m_shortBreakMinutes);
    object.insert(QStringLiteral("longBreakMinutes"), m_longBreakMinutes);
    object.insert(QStringLiteral("roundsBeforeLongBreak"), m_rounds);
    object.insert(QStringLiteral("completedDate"), QDate::currentDate().toString(Qt::ISODate));
    object.insert(QStringLiteral("completedFocus"), m_completedFocus);
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    return file.commit();
}

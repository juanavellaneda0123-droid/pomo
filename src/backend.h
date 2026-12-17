#pragma once

#include <QDate>
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVector>
#include <functional>

// Owns the timer, the cycle between focus and breaks, and the small state file
// that remembers the day's completed focus sessions and the chosen lengths.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(int mode READ mode NOTIFY changed)
    Q_PROPERTY(qint64 remaining READ remaining NOTIFY changed)
    Q_PROPERTY(qint64 total READ total NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(int completedFocus READ completedFocus NOTIFY changed)
    Q_PROPERTY(int round READ round NOTIFY changed)
    Q_PROPERTY(int roundsBeforeLongBreak READ roundsBeforeLongBreak NOTIFY changed)
    Q_PROPERTY(int focusMinutes READ focusMinutes NOTIFY changed)
    Q_PROPERTY(int shortBreakMinutes READ shortBreakMinutes NOTIFY changed)
    Q_PROPERTY(int longBreakMinutes READ longBreakMinutes NOTIFY changed)
    Q_PROPERTY(bool sessionActive READ sessionActive NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)
    Q_PROPERTY(QString noticeKey READ noticeKey NOTIFY noticeChanged)
    Q_PROPERTY(bool noticeIsWarning READ noticeIsWarning NOTIFY noticeChanged)
    Q_PROPERTY(int completions READ completions NOTIFY completed)

public:
    enum Mode { Focus = 0, ShortBreak = 1, LongBreak = 2 };
    Q_ENUM(Mode)

    using Notifier = std::function<bool(const QString &title, const QString &body)>;

    explicit Backend(const QString &stateDirectory = {}, QObject *parent = nullptr, Notifier notifier = {});
    ~Backend() override;

    int mode() const { return m_mode; }
    qint64 remaining() const { return m_remainingMs; }
    qint64 total() const { return m_totalMs; }
    bool running() const { return m_running; }
    int completedFocus() const { return m_completedFocus; }
    int round() const { return m_round; }
    int roundsBeforeLongBreak() const { return m_rounds; }
    int focusMinutes() const { return m_focusMinutes; }
    int shortBreakMinutes() const { return m_shortBreakMinutes; }
    int longBreakMinutes() const { return m_longBreakMinutes; }
    bool sessionActive() const { return m_running || m_remainingMs != m_totalMs; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    QString noticeKey() const { return m_noticeKey; }
    bool noticeIsWarning() const { return m_noticeWarning; }
    int completions() const { return m_completions; }

    Q_INVOKABLE void startPause();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void skip();
    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void adjustMinutes(int delta);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void dismissNotice();

    // Drives the same countdown the internal timer tick uses, for tests.
    void advanceMs(qint64 ms);

signals:
    void changed();
    void noticeChanged();
    void completed();

private:
    struct Snapshot {
        int mode;
        qint64 remainingMs;
        qint64 totalMs;
        int completedFocus;
        int round;
        QDate completedDate;
        int focusMinutes;
        int shortBreakMinutes;
        int longBreakMinutes;
        int rounds;
    };

    void tick();
    void finishPhase();
    void goToMode(int nextMode);
    void pushUndo();
    Snapshot snapshot() const;
    void applySnapshot(const Snapshot &snapshot);
    void loadState();
    bool saveState();
    void setNotice(const QString &key, bool warning = false);
    qint64 modeDurationMs(int mode) const;
    static int clampMinutes(int value);

    QString m_stateDirectory;
    QString m_statePath;
    Notifier m_notifier;

    int m_mode = Focus;
    qint64 m_remainingMs = 25 * 60 * 1000;
    qint64 m_totalMs = 25 * 60 * 1000;
    bool m_running = false;
    int m_completedFocus = 0;
    int m_round = 0;
    int m_rounds = 4;
    QDate m_completedDate;
    int m_focusMinutes = 25;
    int m_shortBreakMinutes = 5;
    int m_longBreakMinutes = 15;
    int m_completions = 0;

    QTimer m_timer;
    QElapsedTimer m_clock;
    QTimer m_noticeTimer;
    QString m_noticeKey;
    bool m_noticeWarning = false;

    QVector<Snapshot> m_undo;
    QVector<Snapshot> m_redo;
};

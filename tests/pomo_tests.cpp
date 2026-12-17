#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <utility>
#include <vector>

#include "backend.h"
#include "theme.h"
#include "translator.h"

class PomoTests : public QObject {
    Q_OBJECT

private slots:
    void startsPausedAndToggles()
    {
        QTemporaryDir dir;
        Backend backend(dir.path(), nullptr, alwaysNotify());
        QCOMPARE(backend.mode(), int(Backend::Focus));
        QCOMPARE(backend.remaining(), qint64(25 * 60000));
        QCOMPARE(backend.total(), qint64(25 * 60000));
        QVERIFY(!backend.running());
        QVERIFY(!backend.sessionActive());

        backend.startPause();
        QVERIFY(backend.running());
        QVERIFY(backend.sessionActive());
        backend.advanceMs(60000);
        QVERIFY(backend.remaining() <= 24 * 60000);
        QVERIFY(backend.remaining() > 24 * 60000 - 1000);

        backend.startPause();
        QVERIFY(!backend.running());
        QVERIFY(backend.sessionActive());
        const qint64 pausedAt = backend.remaining();
        QTest::qWait(30);
        QCOMPARE(backend.remaining(), pausedAt);

        backend.startPause();
        QVERIFY(backend.running());
        backend.startPause();
        QVERIFY(!backend.running());
    }

    void focusCompletionCyclesThroughBreaks()
    {
        QTemporaryDir dir;
        std::vector<std::pair<QString, QString>> sent;
        Backend backend(dir.path(), nullptr, recorder(sent));

        for (int cycle = 1; cycle <= 4; ++cycle) {
            backend.startPause();
            backend.advanceMs(backend.total());
            QCOMPARE(backend.completedFocus(), cycle);
            QCOMPARE(backend.round(), cycle);
            QVERIFY(!backend.running());
            QCOMPARE(backend.noticeKey(), QString(cycle == 4 ? "focusComplete" : "focusComplete"));
            QVERIFY(backend.noticeIsWarning() == false);

            const bool longBreak = cycle == 4;
            QCOMPARE(backend.mode(), int(longBreak ? Backend::LongBreak : Backend::ShortBreak));
            QCOMPARE(backend.total(), qint64((longBreak ? 15 : 5) * 60000));
            QCOMPARE(backend.remaining(), backend.total());
            QVERIFY(sent.back().first == QStringLiteral("Focus complete"));
            QVERIFY(sent.back().second == (longBreak ? QStringLiteral("Time for a long break.")
                                                      : QStringLiteral("Time for a short break.")));

            backend.startPause();
            backend.advanceMs(backend.total());
            QCOMPARE(backend.mode(), int(Backend::Focus));
            QCOMPARE(backend.total(), qint64(25 * 60000));
            QCOMPARE(backend.completedFocus(), cycle);
            QCOMPARE(backend.round(), longBreak ? 0 : cycle);
            QVERIFY(!backend.running());
            QCOMPARE(backend.noticeKey(), QStringLiteral("breakComplete"));
            QVERIFY(sent.back().first == QStringLiteral("Break over"));
            QVERIFY(sent.back().second == QStringLiteral("Ready to focus again."));
        }
        QCOMPARE(backend.completions(), 8);
        QCOMPARE(sent.size(), size_t(8));
    }

    void skipDoesNotCountFocus()
    {
        QTemporaryDir dir;
        std::vector<std::pair<QString, QString>> sent;
        Backend backend(dir.path(), nullptr, recorder(sent));

        backend.startPause();
        backend.advanceMs(60000);
        backend.skip();
        QCOMPARE(backend.mode(), int(Backend::ShortBreak));
        QCOMPARE(backend.completedFocus(), 0);
        QCOMPARE(backend.round(), 0);
        QVERIFY(!backend.running());
        QCOMPARE(backend.remaining(), qint64(5 * 60000));
        QVERIFY(sent.empty());

        backend.skip();
        QCOMPARE(backend.mode(), int(Backend::Focus));
        QCOMPARE(backend.remaining(), qint64(25 * 60000));

        backend.setMode(Backend::LongBreak);
        QCOMPARE(backend.mode(), int(Backend::LongBreak));
        backend.skip();
        QCOMPARE(backend.mode(), int(Backend::Focus));
        QCOMPARE(backend.round(), 0);
    }

    void resetAndUndoRestoreRemaining()
    {
        QTemporaryDir dir;
        Backend backend(dir.path(), nullptr, alwaysNotify());

        backend.startPause();
        backend.advanceMs(60000);
        backend.reset();
        QVERIFY(!backend.running());
        QCOMPARE(backend.remaining(), backend.total());
        QVERIFY(backend.canUndo());
        QVERIFY(!backend.canRedo());

        backend.undo();
        QVERIFY(!backend.running());
        QVERIFY(backend.remaining() <= 24 * 60000);
        QVERIFY(backend.remaining() > 24 * 60000 - 1000);
        QVERIFY(backend.canRedo());
        QVERIFY(!backend.canUndo());

        backend.redo();
        QCOMPARE(backend.remaining(), backend.total());
        QVERIFY(backend.canUndo());
        QVERIFY(!backend.canRedo());
    }

    void adjustingMinutesUndoRedoAndPersists()
    {
        QTemporaryDir dir;
        Backend backend(dir.path(), nullptr, alwaysNotify());
        QVERIFY(!backend.canUndo());

        backend.adjustMinutes(5);
        QCOMPARE(backend.focusMinutes(), 30);
        QCOMPARE(backend.remaining(), qint64(30 * 60000));
        QCOMPARE(backend.noticeKey(), QStringLiteral("lengthChanged"));
        QVERIFY(backend.canUndo());

        backend.adjustMinutes(-2);
        QCOMPARE(backend.focusMinutes(), 28);

        backend.undo();
        QCOMPARE(backend.focusMinutes(), 30);
        backend.undo();
        QCOMPARE(backend.focusMinutes(), 25);
        QVERIFY(!backend.canUndo());
        QVERIFY(backend.canRedo());

        backend.redo();
        QCOMPARE(backend.focusMinutes(), 30);
        QVERIFY(backend.canRedo());
        backend.redo();
        QCOMPARE(backend.focusMinutes(), 28);
        QVERIFY(!backend.canRedo());

        backend.adjustMinutes(-1);
        QCOMPARE(backend.focusMinutes(), 27);
        QVERIFY(!backend.canRedo());
        backend.undo();
        QCOMPARE(backend.focusMinutes(), 28);

        // A fresh process reads the adjusted length back.
        Backend reloaded(dir.path(), nullptr, alwaysNotify());
        QCOMPARE(reloaded.focusMinutes(), 28);
        QCOMPARE(reloaded.remaining(), qint64(28 * 60000));
        QCOMPARE(reloaded.mode(), int(Backend::Focus));
    }

    void adjustMinutesForBreakAndClampAndMidSession()
    {
        QTemporaryDir dir;
        Backend backend(dir.path(), nullptr, alwaysNotify());

        backend.startPause();
        backend.advanceMs(60000);
        backend.adjustMinutes(5);
        QCOMPARE(backend.total(), qint64(30 * 60000));
        QCOMPARE(backend.remaining(), qint64(29 * 60000));
        QVERIFY(backend.running());

        backend.setMode(Backend::ShortBreak);
        backend.adjustMinutes(10);
        QCOMPARE(backend.shortBreakMinutes(), 15);
        QCOMPARE(backend.remaining(), qint64(15 * 60000));

        backend.setMode(Backend::LongBreak);
        backend.adjustMinutes(-100);
        QCOMPARE(backend.longBreakMinutes(), 1);
        QCOMPARE(backend.remaining(), qint64(60000));
        backend.adjustMinutes(-1);
        QCOMPARE(backend.longBreakMinutes(), 1);
        backend.adjustMinutes(1000);
        QCOMPARE(backend.longBreakMinutes(), 90);
    }

    void statePersistsCompletedFocusForTodayOnly()
    {
        QTemporaryDir dir;
        {
            Backend backend(dir.path(), nullptr, alwaysNotify());
            backend.startPause();
            backend.advanceMs(backend.total());
            QCOMPARE(backend.completedFocus(), 1);
        }
        {
            Backend reloaded(dir.path(), nullptr, alwaysNotify());
            QCOMPARE(reloaded.completedFocus(), 1);
            QCOMPARE(reloaded.mode(), int(Backend::Focus));
            QVERIFY(!reloaded.running());
        }

        const QByteArray oldDay = R"({
            "version": 1,
            "focusMinutes": 25,
            "shortBreakMinutes": 5,
            "longBreakMinutes": 15,
            "roundsBeforeLongBreak": 4,
            "completedDate": "2000-01-01",
            "completedFocus": 9
        })";
        QVERIFY(writeFile(dir.path() + "/state.json", oldDay));
        Backend nextDay(dir.path(), nullptr, alwaysNotify());
        QCOMPARE(nextDay.completedFocus(), 0);
        QCOMPARE(nextDay.focusMinutes(), 25);
    }

    void corruptStateFallsBackWithNotice()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.path() + "/state.json", "{not json"));
        Backend backend(dir.path(), nullptr, alwaysNotify());
        QCOMPARE(backend.focusMinutes(), 25);
        QCOMPARE(backend.completedFocus(), 0);
        QCOMPARE(backend.noticeKey(), QStringLiteral("stateLoadFailed"));
        QVERIFY(backend.noticeIsWarning());
        backend.dismissNotice();
        QVERIFY(backend.noticeKey().isEmpty());
        QVERIFY(!backend.noticeIsWarning());
    }

    void saveFailureIsReported()
    {
        QTemporaryDir dir;
        const QString blocked = dir.path() + "/blocked";
        QVERIFY(writeFile(blocked, "not a directory"));
        Backend backend(blocked, nullptr, alwaysNotify());
        backend.adjustMinutes(1);
        QCOMPARE(backend.focusMinutes(), 26);
        QCOMPARE(backend.noticeKey(), QStringLiteral("stateSaveFailed"));
        QVERIFY(backend.noticeIsWarning());
    }

    void notifierFailureIsReported()
    {
        QTemporaryDir dir;
        Backend backend(dir.path(), nullptr, [](const QString &, const QString &) { return false; });
        backend.startPause();
        backend.advanceMs(backend.total());
        QCOMPARE(backend.noticeKey(), QStringLiteral("notifyUnavailable"));
        QVERIFY(backend.noticeIsWarning());
        QCOMPARE(backend.mode(), int(Backend::ShortBreak));
        QCOMPARE(backend.completedFocus(), 1);
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QVERIFY(writeFile(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        QVERIFY(writeFile(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(writeFile(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(writeFile(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Not in any catalog").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(writeFile(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(writeFile(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorReloadsWhenLanguageChanges()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.path() + "/language", "en\n"));
        QVERIFY(writeFile(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        QVERIFY(writeFile(dir.path() + "/de.json", R"({"Save": "Speichern"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(writeFile(dir.path() + "/language", "de\n"));
        QTRY_COMPARE(translator.language(), QString("de"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Speichern"));
        QVERIFY(writeFile(dir.path() + "/language", "da\n"));
        QTRY_COMPARE(translator.language(), QString("da"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.path() + "/language", "ru\n"));
        QVERIFY(writeFile(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"}})"));
        QVERIFY(writeFile(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

    void translatorSetsRightToLeftDirection()
    {
        QTemporaryDir dir;
        QVERIFY(writeFile(dir.path() + "/language", "ar\n"));
        QVERIFY(writeFile(dir.path() + "/ar.json", R"({"Save": "حفظ"})"));
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("ar"));
        QCOMPARE(QGuiApplication::layoutDirection(), Qt::RightToLeft);
    }

private:
    static Backend::Notifier alwaysNotify()
    {
        return [](const QString &, const QString &) { return true; };
    }

    static Backend::Notifier recorder(std::vector<std::pair<QString, QString>> &sent)
    {
        return [&sent](const QString &title, const QString &body) {
            sent.emplace_back(title, body);
            return true;
        };
    }

    static bool writeFile(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;
        return file.write(contents) == contents.size();
    }
};

QTEST_MAIN(PomoTests)
#include "pomo_tests.moc"

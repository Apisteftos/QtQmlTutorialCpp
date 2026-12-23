// Preferences test
//
// The settings file is in a temporary folder.

#include "backend/preferences.hpp"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class PreferencesTest : public QObject {
    Q_OBJECT

private slots:
    void defaultsAndPersistence()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("settings.ini"));
        {
            Preferences preferences{path};
            QVERIFY(preferences.newestFirst());  // the default
            preferences.setNewestFirst(false);
        }
        Preferences again{path};
        QVERIFY(!again.newestFirst());
        QVERIFY(again.problem().isEmpty());
        QVERIFY(QFile::exists(path));
    }

    void unwritableLocationIsReported()
    {
        // QSettings creates missing folders. A *file* in the way cannot be turned into a folder.
        QTemporaryDir dir;
        QFile blocker{dir.filePath(QStringLiteral("blocker"))};
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();

        Preferences preferences{dir.filePath(QStringLiteral("blocker/settings.ini"))};
        preferences.setNewestFirst(false);
        QVERIFY(!preferences.problem().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PreferencesTest)
#include "preferences_test.moc"

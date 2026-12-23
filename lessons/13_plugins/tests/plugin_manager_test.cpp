// PluginManager test
//
// Loads the real plugins from the build folder and checks the error handling
// with a folder that contains a file that is not a plugin.

#include "backend/plugin_manager.hpp"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class PluginManagerTest : public QObject {
    Q_OBJECT

private slots:
    void findsBothPluginsInOrder()
    {
        PluginManager manager;
        QVERIFY2(!qEnvironmentVariableIsEmpty("TUTORIAL_PLUGIN_DIR"), "run the test with CTest");
        QCOMPARE(manager.names(), (QStringList{QStringLiteral("Reverse"), QStringLiteral("Uppercase")}));
        QVERIFY(manager.errors().isEmpty());
    }

    void pluginsDoTheirWork()
    {
        PluginManager manager;
        QCOMPARE(manager.apply(QStringLiteral("Uppercase"), QStringLiteral("Hello")), QStringLiteral("HELLO"));
        QCOMPARE(manager.apply(QStringLiteral("Reverse"), QStringLiteral("abc")), QStringLiteral("cba"));
        QCOMPARE(manager.apply(QStringLiteral("Reverse"), QString::fromUtf8("a\xF0\x9F\x98\x80")),
                 QString::fromUtf8("\xF0\x9F\x98\x80" "a"));
    }

    void unknownNameLeavesTheTextAlone()
    {
        PluginManager manager;
        QCOMPARE(manager.apply(QStringLiteral("Nothing"), QStringLiteral("same")), QStringLiteral("same"));
    }

    void brokenFileIsReportedNotFatal()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile broken{dir.filePath(QStringLiteral("broken_filter.so"))};
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("this is not a shared library");
        broken.close();

        PluginManager manager;
        QSignalSpy changed{&manager, &PluginManager::pluginsChanged};
        manager.setPluginDir(dir.path());
        QVERIFY(manager.names().isEmpty());
        QCOMPARE(manager.errors().size(), 1);
        QVERIFY(manager.errors().first().startsWith(QStringLiteral("broken_filter.so")));
        QVERIFY(changed.count() >= 1);
    }

    void missingFolderGivesNoPlugins()
    {
        PluginManager manager;
        manager.setPluginDir(QStringLiteral("/this/folder/does/not/exist"));
        QVERIFY(manager.names().isEmpty());
        QVERIFY(manager.errors().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PluginManagerTest)
#include "plugin_manager_test.moc"

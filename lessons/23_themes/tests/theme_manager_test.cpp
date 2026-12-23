// ThemeManager test

#include "backend/theme_manager.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class ThemeManagerTest : public QObject {
    Q_OBJECT

private slots:
    void theListHasAllThemes()
    {
        ThemeManager manager;
        QAbstractItemModelTester tester{&manager, QAbstractItemModelTester::FailureReportingMode::QtTest};
        QCOMPARE(manager.rowCount(), 15);
        QCOMPARE(manager.data(manager.index(0), ThemeManager::NameRole).toString(), QString{"Light"});
        QCOMPARE(manager.data(manager.index(4), ThemeManager::NameRole).toString(), QString{"Dracula"});
        QVERIFY(manager.data(manager.index(4), ThemeManager::DarkRole).toBool());
        QVERIFY(!manager.data(manager.index(99), ThemeManager::NameRole).isValid());
        QCOMPARE(manager.roleNames().value(ThemeManager::PrimaryRole), QByteArray{"swatchPrimary"});
    }

    void changingTheThemeChangesEveryColorWithOneSignal()
    {
        ThemeManager manager;
        QSignalSpy changed{&manager, &ThemeManager::themeChanged};
        const QColor lightBackground = manager.background();

        manager.setCurrentIndex(4);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(manager.name(), QString{"Dracula"});
        QVERIFY(manager.dark());
        QCOMPARE(manager.background(), QColor{"#282a36"});
        QVERIFY(manager.background() != lightBackground);
        QVERIFY(manager.text() != manager.background());

        manager.setCurrentIndex(4);  // the same theme again: no signal
        QCOMPARE(changed.count(), 1);
    }

    void aWrongIndexIsIgnored()
    {
        ThemeManager manager;
        manager.setCurrentIndex(3);
        QSignalSpy changed{&manager, &ThemeManager::themeChanged};
        manager.setCurrentIndex(-1);
        manager.setCurrentIndex(15);
        manager.setCurrentIndex(1000);
        QCOMPARE(manager.currentIndex(), 3);
        QCOMPARE(changed.count(), 0);
    }

    void nextAndPreviousGoAround()
    {
        ThemeManager manager;
        manager.previous();
        QCOMPARE(manager.currentIndex(), 14);  // from the first to the last
        manager.next();
        QCOMPARE(manager.currentIndex(), 0);   // from the last to the first
        manager.next();
        QCOMPARE(manager.currentIndex(), 1);
    }

    void selectByNameIgnoresCase()
    {
        ThemeManager manager;
        QVERIFY(manager.selectByName("violet"));
        QCOMPARE(manager.name(), QString{"Violet"});
        QVERIFY(manager.selectByName("HIGH CONTRAST"));
        QVERIFY(!manager.selectByName("no such theme"));
        QCOMPARE(manager.name(), QString{"High contrast"});  // unchanged by the failed call
    }

    void theContrastIsReported()
    {
        ThemeManager manager;
        QVERIFY(manager.textContrast() >= 4.5);
        manager.selectByName("High contrast");
        QVERIFY(qAbs(manager.textContrast() - 21.0) < 0.01);
    }

    void theStartThemeCanBeChosenByTheEnvironment()
    {
        qputenv("TUTORIAL_THEME", "nord");
        ThemeManager chosen;
        QCOMPARE(chosen.name(), QString{"Nord"});
        qputenv("TUTORIAL_THEME", "unknown");
        ThemeManager fallback;
        QCOMPARE(fallback.name(), QString{"Light"});
        qunsetenv("TUTORIAL_THEME");
    }
};

QTEST_GUILESS_MAIN(ThemeManagerTest)
#include "theme_manager_test.moc"

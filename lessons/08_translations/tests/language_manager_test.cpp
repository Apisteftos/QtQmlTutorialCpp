// LanguageManager test
//
// Checks that the compiled translations are found and that the plural forms
// are right for each language.

#include "backend/language_manager.hpp"

#include <QCoreApplication>
#include <QSignalSpy>
#include <QTest>

namespace {
QString translated(const char* text, int n = -1)
{
    return QCoreApplication::translate("Main", text, nullptr, n);
}
}  // namespace

class LanguageManagerTest : public QObject {
    Q_OBJECT

private slots:
    void startsInEnglish()
    {
        LanguageManager manager;
        QCOMPARE(manager.language(), QStringLiteral("en"));
        QCOMPARE(translated("%n task(s) open", 1), QStringLiteral("1 task open"));
        QCOMPARE(translated("%n task(s) open", 3), QStringLiteral("3 tasks open"));
    }

    void german()
    {
        LanguageManager manager;
        QSignalSpy spy{&manager, &LanguageManager::languageChanged};
        manager.setLanguage(QStringLiteral("de"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(translated("Language"), QStringLiteral("Sprache"));
        QCOMPARE(translated("%n task(s) open", 1), QStringLiteral("1 Aufgabe offen"));
        QCOMPARE(translated("%n task(s) open", 2), QStringLiteral("2 Aufgaben offen"));
    }

    void greek()
    {
        LanguageManager manager;
        manager.setLanguage(QStringLiteral("el"));
        QCOMPARE(translated("Language"), QString::fromUtf8("\u0393\u03bb\u03ce\u03c3\u03c3\u03b1"));
        QVERIFY(translated("%n task(s) open", 1) != translated("%n task(s) open", 2));
    }

    void unknownLanguageIsIgnored()
    {
        LanguageManager manager;
        manager.setLanguage(QStringLiteral("de"));
        manager.setLanguage(QStringLiteral("xx"));
        QCOMPARE(manager.language(), QStringLiteral("de"));
    }

    void translatorIsRemovedWithTheManager()
    {
        {
            LanguageManager manager;
            manager.setLanguage(QStringLiteral("de"));
        }
        QCOMPARE(translated("Language"), QStringLiteral("Language"));
    }
};

QTEST_GUILESS_MAIN(LanguageManagerTest)
#include "language_manager_test.moc"

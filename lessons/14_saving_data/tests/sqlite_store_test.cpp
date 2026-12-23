// SQLite store test
//
// Uses a database file in a temporary folder.

#include "backend/sqlite_store.hpp"

#include <QTemporaryDir>
#include <QTest>

class SqliteStoreTest : public QObject {
    Q_OBJECT

private slots:
    void addListRemove()
    {
        QTemporaryDir dir;
        SqliteNoteStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("notes.db"))).has_value());

        const auto first = store.add({0, "First", "one", 10});
        const auto second = store.add({0, "Second", "two", 20});
        QVERIFY(first.has_value() && second.has_value());
        QVERIFY(*second > *first);

        auto all = store.all();
        QVERIFY(all.has_value());
        QCOMPARE(all->size(), std::size_t{2});
        QCOMPARE(all->at(0).title, std::string{"First"});

        QVERIFY(store.remove(*first).has_value());
        QCOMPARE(store.all()->size(), std::size_t{1});
    }

    void dataSurvivesReopening()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("notes.db"));
        {
            SqliteNoteStore store;
            QVERIFY(store.open(path).has_value());
            QVERIFY(store.add({0, "Kept", "", 1}).has_value());
        }
        SqliteNoteStore again;
        QVERIFY(again.open(path).has_value());
        QCOMPARE(again.all()->size(), std::size_t{1});
    }

    void quotesAreOnlyText()
    {
        QTemporaryDir dir;
        SqliteNoteStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("notes.db"))).has_value());
        const std::string evil = "x'); DROP TABLE notes; --";
        QVERIFY(store.add({0, evil, "", 1}).has_value());
        const auto all = store.all();
        QVERIFY(all.has_value());
        QCOMPARE(all->at(0).title, evil);
    }

    void invalidNoteIsRefused()
    {
        QTemporaryDir dir;
        SqliteNoteStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("notes.db"))).has_value());
        QVERIFY(!store.add({0, " ", "", 1}).has_value());
    }

    void cannotOpenInAMissingFolder()
    {
        QTemporaryDir dir;
        SqliteNoteStore store;
        const auto opened = store.open(dir.filePath(QStringLiteral("missing/folder/notes.db")));
        QVERIFY(!opened.has_value());
        QVERIFY(opened.error().startsWith(QStringLiteral("Cannot open the database")));
    }

    void replaceAllIsAllOrNothing()
    {
        QTemporaryDir dir;
        SqliteNoteStore store;
        QVERIFY(store.open(dir.filePath(QStringLiteral("notes.db"))).has_value());
        QVERIFY(store.add({0, "Old", "", 1}).has_value());

        // The second note is invalid, so the old data must still be there.
        const auto failed = store.replaceAll({{0, "New", "", 2}, {0, "", "", 3}});
        QVERIFY(!failed.has_value());
        QCOMPARE(store.all()->size(), std::size_t{1});
        QCOMPARE(store.all()->at(0).title, std::string{"Old"});

        QVERIFY(store.replaceAll({{0, "A", "", 2}, {0, "B", "", 3}}).has_value());
        QCOMPARE(store.all()->size(), std::size_t{2});
    }
};

QTEST_GUILESS_MAIN(SqliteStoreTest)
#include "sqlite_store_test.moc"

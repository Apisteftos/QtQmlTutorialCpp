// JSON store test
//
// Every test writes into a temporary folder that is deleted afterwards.

#include "backend/json_store.hpp"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class JsonStoreTest : public QObject {
    Q_OBJECT

private slots:
    void roundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("notes.json"));
        const std::vector<notes::Note> list{{1, "First", "Line one", 100}, {2, "Zweite \xC3\xA4", "", 200}};

        QVERIFY(storage::saveJson(path, list).has_value());
        const auto loaded = storage::loadJson(path);
        QVERIFY(loaded.has_value());
        QCOMPARE(loaded->size(), std::size_t{2});
        QCOMPARE(loaded->at(1).title, std::string{"Zweite \xC3\xA4"});
        QCOMPARE(loaded->at(0).created, std::int64_t{100});
    }

    void missingFile()
    {
        QTemporaryDir dir;
        const auto loaded = storage::loadJson(dir.filePath(QStringLiteral("nothing.json")));
        QVERIFY(!loaded.has_value());
        QVERIFY(loaded.error().startsWith(QStringLiteral("Cannot read")));
    }

    void brokenJson()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("broken.json"));
        QFile file{path};
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ \"version\": 1, \"notes\": [ ");
        file.close();
        const auto loaded = storage::loadJson(path);
        QVERIFY(!loaded.has_value());
        QVERIFY(loaded.error().contains(QStringLiteral("not valid JSON")));
    }

    void wrongStructure()
    {
        QTemporaryDir dir;
        const auto write = [&dir](const char* name, const char* text) {
            QFile file{dir.filePath(QString::fromLatin1(name))};
            if (file.open(QIODevice::WriteOnly)) {
                file.write(text);
            }
            return file.fileName();
        };
        QVERIFY(storage::loadJson(write("a.json", "[1, 2]")).error().contains(QStringLiteral("version")));
        QVERIFY(storage::loadJson(write("b.json", "{\"version\": 1}")).error().contains(QStringLiteral("list")));
        QVERIFY(storage::loadJson(write("c.json", "{\"version\": 1, \"notes\": [{\"title\": \"\"}]}"))
                    .error().contains(QStringLiteral("no title")));
    }

    void unwritablePath()
    {
        QTemporaryDir dir;
        const auto saved = storage::saveJson(dir.filePath(QStringLiteral("no/such/folder/x.json")), {});
        QVERIFY(!saved.has_value());
        QVERIFY(saved.error().startsWith(QStringLiteral("Cannot write")));
    }
};

QTEST_GUILESS_MAIN(JsonStoreTest)
#include "json_store_test.moc"

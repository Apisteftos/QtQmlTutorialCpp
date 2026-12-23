// NotesViewModel test
//
// The view model works in a temporary folder, with all three kinds of storage.

#include "backend/notes_view_model.hpp"

#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class NotesViewModelTest : public QObject {
    Q_OBJECT

private slots:
    void addAndRemove()
    {
        QTemporaryDir dir;
        NotesViewModel model;
        model.setDataDir(dir.path());
        model.open();
        QVERIFY(!model.hasError());
        QCOMPARE(model.notes().size(), 0);

        QVERIFY(model.addNote(QStringLiteral("Milk"), QStringLiteral("two bottles")));
        QCOMPARE(model.notes().size(), 1);
        QVERIFY(!model.addNote(QStringLiteral("   "), QStringLiteral("no title")));
        QVERIFY(model.hasError());

        const qint64 id = model.notes().first().toMap().value(QStringLiteral("id")).toLongLong();
        model.removeNote(id);
        QCOMPARE(model.notes().size(), 0);
    }

    void exportAndImport()
    {
        QTemporaryDir dir;
        NotesViewModel model;
        model.setDataDir(dir.path());
        model.open();
        model.addNote(QStringLiteral("One"), {});
        model.addNote(QStringLiteral("Two"), {});
        model.exportJson();
        QVERIFY(!model.hasError());

        const qint64 id = model.notes().first().toMap().value(QStringLiteral("id")).toLongLong();
        model.removeNote(id);
        QCOMPARE(model.notes().size(), 1);

        model.importJson();
        QVERIFY(!model.hasError());
        QCOMPARE(model.notes().size(), 2);
    }

    void importWithoutFileShowsAnError()
    {
        QTemporaryDir dir;
        NotesViewModel model;
        model.setDataDir(dir.path());
        model.open();
        model.importJson();
        QVERIFY(model.hasError());
        QVERIFY(model.status().startsWith(QStringLiteral("Cannot read")));
    }

    void preferenceIsKept()
    {
        QTemporaryDir dir;
        {
            NotesViewModel model;
            model.setDataDir(dir.path());
            model.open();
            model.setNewestFirst(false);
        }
        NotesViewModel again;
        again.setDataDir(dir.path());
        again.open();
        QVERIFY(!again.newestFirst());
    }

    void orderFollowsThePreference()
    {
        QTemporaryDir dir;
        NotesViewModel model;
        model.setDataDir(dir.path());
        model.open();
        model.addNote(QStringLiteral("First"), {});
        model.addNote(QStringLiteral("Second"), {});
        model.setNewestFirst(true);
        QCOMPARE(model.notes().first().toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Second"));
        model.setNewestFirst(false);
        QCOMPARE(model.notes().first().toMap().value(QStringLiteral("title")).toString(), QStringLiteral("First"));
    }

    void temporaryFolderIsRemoved()
    {
        QString path;
        {
            NotesViewModel model;
            model.setDataDir(QStringLiteral(":temporary:"));
            model.open();
            model.addNote(QStringLiteral("Gone soon"), {});
            QVERIFY(!model.hasError());
            path = model.resolvedDir();
            QVERIFY(QFileInfo::exists(path + QStringLiteral("/notes.db")));
        }
        QVERIFY(!QFileInfo::exists(path));
    }

    void folderThatCannotBeCreated()
    {
        NotesViewModel model;
        model.setDataDir(QStringLiteral("/proc/no_such_folder/data"));
        model.open();
        QVERIFY(model.hasError());
    }
};

QTEST_GUILESS_MAIN(NotesViewModelTest)
#include "notes_view_model_test.moc"

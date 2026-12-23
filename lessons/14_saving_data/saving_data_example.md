# Lesson 14: Saving data

## Goal

Save data with `QSettings`, JSON files and SQLite, and handle every error with `std::expected`.

## Screenshot

![Saving data](../../docs/screenshots/14_saving_data.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_14_saving_data
./build/debug/bin/lesson_14_saving_data
```

## Explanation

Three ways to keep data, each for a different job.

| | `QSettings` | JSON file | SQLite (Qt SQL) |
| --- | --- | --- | --- |
| Good for | options, window size, last used values | exchange, export, a document the user owns | many records, search, changes by id |
| Whole file in memory | yes (small) | yes | no, the database reads what it needs |
| Updates | key by key | rewrite the file | single rows, in transactions |
| In this lesson | `Preferences` ("newest first") | `storage::saveJson` / `loadJson` (export and import) | `SqliteNoteStore` (the notes) |

**Error handling with `std::expected`.** Saving can always fail: the disk is full, the folder does not exist, the file is
damaged, the user has no right. The storage functions return `std::expected<T, QString>`: either the value or a text
for the user. The caller must look at the result, and the view model puts the text into `status`. Nothing throws, and
nothing is hidden. The tests exercise each failure: a missing file, broken JSON, a wrong structure, an unwritable folder, a
database in a missing folder.

**JSON.** `QJsonDocument` writes and reads the text. The file has a `version`, so a later version of the program can still read
old files, or refuse files it does not know. The loader checks every part and does not trust the file. `QSaveFile` writes to a
temporary file and replaces the real file only when everything was written, so a crash never leaves a half file.

**SQLite.** `QSqlDatabase` needs the SQL driver plugin `QSQLITE`, which comes with Qt. Every connection has a unique name,
and the class removes it in its destructor (the `QSqlDatabase` value must be out of scope before `removeDatabase`).
`prepare` and `addBindValue` send the values separately from the SQL text, so a title like `x'); DROP TABLE notes; --` is only
text (the test checks it). `replaceAll` uses a transaction: it clears the table and inserts the new notes, and `rollback()` undoes
everything if one insert fails.

**QSettings.** `QSettings(path, QSettings::IniFormat)` keeps a plain INI file at a place we choose. `sync()` writes at once.
Check `status()` to see whether the file could be read or written.

**Where the files go.** `QStandardPaths::AppDataLocation` is the folder for the data of the user. The environment variable
`TUTORIAL_DATA_DIR` chooses another folder, and the value `:temporary:` uses a temporary folder that the view model deletes at the end.
The tests use temporary folders only (`QTemporaryDir` or `:temporary:`). They never touch the real data folder.

**Notes and the QML list.** The list of notes goes to QML as a `QVariantList` of maps. This is fine for a small list.
For larger lists use a list model (lesson 10).

**Test.** A core test (sorting, validation), four Qt Test programs (JSON, SQLite, preferences, view model) and a QML test that adds and
removes a note through the window.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson14
    CORE_SOURCES core/note.cpp core/note.hpp
    BACKEND_SOURCES backend/json_store.cpp backend/json_store.hpp
                    backend/sqlite_store.cpp backend/sqlite_store.hpp
                    backend/preferences.cpp backend/preferences.hpp
                    backend/notes_view_model.cpp backend/notes_view_model.hpp
    QML_FILES qml/Main.qml
    CORE_TESTS tests/note_test.cpp
    BACKEND_TESTS tests/json_store_test.cpp tests/sqlite_store_test.cpp
                  tests/preferences_test.cpp tests/notes_view_model_test.cpp
    LINK_LIBRARIES Qt6::Sql
    QML_TEST_DIR tests)

# The app and the tests never write to the real data folder.
foreach(test IN ITEMS 14_saving_data_smoke 14_saving_data_qml_test)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "TUTORIAL_DATA_DIR=:temporary:")
endforeach()
```

#### `main.cpp`

```cpp
// Lesson 14: Saving data
//
// Saves notes three ways: preferences with QSettings, an export file in JSON and
// a database with SQLite through Qt SQL. All errors are returned, not hidden.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson14", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/json_store.cpp`

```cpp
#include "backend/json_store.hpp"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace storage {

namespace {
constexpr int formatVersion = 1;
}

std::expected<void, QString> saveJson(const QString& path, const std::vector<notes::Note>& list)
{
    QJsonArray array;
    for (const notes::Note& note : list) {
        array.append(QJsonObject{
            {QStringLiteral("id"), static_cast<qint64>(note.id)},
            {QStringLiteral("title"), QString::fromStdString(note.title)},
            {QStringLiteral("body"), QString::fromStdString(note.body)},
            {QStringLiteral("created"), static_cast<qint64>(note.created)},
        });
    }
    const QJsonObject root{{QStringLiteral("version"), formatVersion}, {QStringLiteral("notes"), array}};

    // QSaveFile writes to a temporary file and renames it when commit() succeeds.
    // A crash or a full disk never leaves a half written file in place of the old one.
    QSaveFile file{path};
    if (!file.open(QIODevice::WriteOnly)) {
        return std::unexpected{QStringLiteral("Cannot write %1: %2").arg(path, file.errorString())};
    }
    file.write(QJsonDocument{root}.toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        return std::unexpected{QStringLiteral("Cannot finish writing %1: %2").arg(path, file.errorString())};
    }
    return {};
}

std::expected<std::vector<notes::Note>, QString> loadJson(const QString& path)
{
    QFile file{path};
    if (!file.open(QIODevice::ReadOnly)) {
        return std::unexpected{QStringLiteral("Cannot read %1: %2").arg(path, file.errorString())};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        return std::unexpected{QStringLiteral("The file is not valid JSON (%1 at byte %2)")
                                   .arg(parseError.errorString())
                                   .arg(parseError.offset)};
    }

    const QJsonObject root = document.object();
    if (root.value(QStringLiteral("version")).toInt() != formatVersion) {
        return std::unexpected{QStringLiteral("Unsupported file version")};
    }
    if (!root.value(QStringLiteral("notes")).isArray()) {
        return std::unexpected{QStringLiteral("The file has no list of notes")};
    }

    std::vector<notes::Note> result;
    for (const QJsonValue& value : root.value(QStringLiteral("notes")).toArray()) {
        const QJsonObject object = value.toObject();
        notes::Note note;
        note.id = object.value(QStringLiteral("id")).toInteger();
        note.title = object.value(QStringLiteral("title")).toString().toStdString();
        note.body = object.value(QStringLiteral("body")).toString().toStdString();
        note.created = object.value(QStringLiteral("created")).toInteger();
        if (!notes::isValid(note)) {
            return std::unexpected{QStringLiteral("A note in the file has no title")};
        }
        result.push_back(std::move(note));
    }
    return result;
}

}  // namespace storage
```

#### `backend/json_store.hpp`

```cpp
#pragma once

// Notes as a JSON file. Every function returns std::expected: either the
// value or a text that says what went wrong. Nothing throws and nothing is
// ignored.

#include "core/note.hpp"

#include <QString>

#include <expected>
#include <vector>

namespace storage {

std::expected<void, QString> saveJson(const QString& path, const std::vector<notes::Note>& list);
std::expected<std::vector<notes::Note>, QString> loadJson(const QString& path);

}  // namespace storage
```

#### `backend/notes_view_model.cpp`

```cpp
#include "backend/notes_view_model.hpp"

#include "backend/json_store.hpp"

#include <QDateTime>
#include <QDir>
#include <QStandardPaths>

NotesViewModel::NotesViewModel(QObject* parent)
    : QObject{parent}
{
}

QString NotesViewModel::dataDir() const
{
    return m_dataDir;
}

void NotesViewModel::setDataDir(const QString& dir)
{
    if (m_dataDir == dir) {
        return;
    }
    m_dataDir = dir;
    emit dataDirChanged();
    if (m_open) {
        open();
    }
}

void NotesViewModel::componentComplete()
{
    open();
}

void NotesViewModel::open()
{
    m_open = true;
    m_temporaryDir.reset();

    QString dir = m_dataDir.isEmpty() ? qEnvironmentVariable("TUTORIAL_DATA_DIR") : m_dataDir;
    if (dir.isEmpty()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }
    if (dir == QStringLiteral(":temporary:")) {
        m_temporaryDir = std::make_unique<QTemporaryDir>();
        dir = m_temporaryDir->path();
    }
    m_resolvedDir = dir;

    if (!QDir{}.mkpath(dir)) {
        setStatus(tr("Cannot create the folder for the data"), true);
        return;
    }
    if (auto opened = m_database.open(QDir{dir}.filePath(QStringLiteral("notes.db"))); !opened) {
        setStatus(opened.error(), true);
        return;
    }
    m_preferences = std::make_unique<Preferences>(QDir{dir}.filePath(QStringLiteral("settings.ini")));
    if (const QString problem = m_preferences->problem(); !problem.isEmpty()) {
        setStatus(problem, true);
        return;
    }
    emit newestFirstChanged();
    reloadNotes();
}

QString NotesViewModel::jsonPath() const
{
    return QDir{m_resolvedDir}.filePath(QStringLiteral("notes.json"));
}

void NotesViewModel::reloadNotes()
{
    auto all = m_database.all();
    if (!all) {
        setStatus(all.error(), true);
        return;
    }
    m_notes = std::move(*all);
    notes::sortNotes(m_notes, newestFirst());
    emit notesChanged();
    setStatus(tr("%n note(s)", "", static_cast<int>(m_notes.size())), false);
}

QString NotesViewModel::resolvedDir() const
{
    return m_resolvedDir;
}

QVariantList NotesViewModel::notes() const
{
    QVariantList result;
    for (const notes::Note& note : m_notes) {
        result.append(QVariantMap{
            {QStringLiteral("id"), static_cast<qint64>(note.id)},
            {QStringLiteral("title"), QString::fromStdString(note.title)},
            {QStringLiteral("body"), QString::fromStdString(note.body)},
            {QStringLiteral("created"),
             QDateTime::fromSecsSinceEpoch(note.created).toString(QStringLiteral("yyyy-MM-dd HH:mm"))},
        });
    }
    return result;
}

bool NotesViewModel::newestFirst() const
{
    return m_preferences ? m_preferences->newestFirst() : true;
}

void NotesViewModel::setNewestFirst(bool value)
{
    if (!m_preferences || m_preferences->newestFirst() == value) {
        return;
    }
    m_preferences->setNewestFirst(value);
    if (const QString problem = m_preferences->problem(); !problem.isEmpty()) {
        setStatus(problem, true);
    }
    emit newestFirstChanged();
    notes::sortNotes(m_notes, value);
    emit notesChanged();
}

QString NotesViewModel::status() const
{
    return m_status;
}

bool NotesViewModel::hasError() const
{
    return m_hasError;
}

void NotesViewModel::setStatus(const QString& text, bool error)
{
    m_status = text;
    m_hasError = error;
    emit statusChanged();
}

bool NotesViewModel::addNote(const QString& title, const QString& body)
{
    notes::Note note;
    note.title = title.toStdString();
    note.body = body.toStdString();
    note.created = QDateTime::currentSecsSinceEpoch();
    if (!notes::isValid(note)) {
        setStatus(tr("A note needs a title"), true);
        return false;
    }
    if (auto added = m_database.add(note); !added) {
        setStatus(added.error(), true);
        return false;
    }
    reloadNotes();
    return true;
}

void NotesViewModel::removeNote(qint64 id)
{
    if (auto removed = m_database.remove(id); !removed) {
        setStatus(removed.error(), true);
        return;
    }
    reloadNotes();
}

void NotesViewModel::exportJson()
{
    if (auto saved = storage::saveJson(jsonPath(), m_notes); !saved) {
        setStatus(saved.error(), true);
        return;
    }
    setStatus(tr("Exported %n note(s) to notes.json", "", static_cast<int>(m_notes.size())), false);
}

void NotesViewModel::importJson()
{
    auto loaded = storage::loadJson(jsonPath());
    if (!loaded) {
        setStatus(loaded.error(), true);
        return;
    }
    if (auto replaced = m_database.replaceAll(*loaded); !replaced) {
        setStatus(replaced.error(), true);
        return;
    }
    reloadNotes();
    setStatus(tr("Imported %n note(s) from notes.json", "", static_cast<int>(m_notes.size())), false);
}
```

#### `backend/notes_view_model.hpp`

```cpp
#pragma once

// The view model of the notes screen. It chooses the data folder, opens the
// three kinds of storage and turns every error into the text "status".

#include "backend/preferences.hpp"
#include "backend/sqlite_store.hpp"

#include <QObject>
#include <QQmlParserStatus>
#include <QTemporaryDir>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

class NotesViewModel : public QObject, public QQmlParserStatus {
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)

    // "" uses TUTORIAL_DATA_DIR or the standard data folder of the user.
    // ":temporary:" uses a temporary folder that is deleted at the end.
    Q_PROPERTY(QString dataDir READ dataDir WRITE setDataDir NOTIFY dataDirChanged)
    Q_PROPERTY(QVariantList notes READ notes NOTIFY notesChanged)
    Q_PROPERTY(bool newestFirst READ newestFirst WRITE setNewestFirst NOTIFY newestFirstChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool hasError READ hasError NOTIFY statusChanged)

public:
    explicit NotesViewModel(QObject* parent = nullptr);

    QString dataDir() const;
    void setDataDir(const QString& dir);
    // The folder that is really used. Empty before open().
    QString resolvedDir() const;
    QVariantList notes() const;
    bool newestFirst() const;
    void setNewestFirst(bool value);
    QString status() const;
    bool hasError() const;

    Q_INVOKABLE bool addNote(const QString& title, const QString& body);
    Q_INVOKABLE void removeNote(qint64 id);
    Q_INVOKABLE void exportJson();
    Q_INVOKABLE void importJson();

    // Opens the folder and the storage. Called by QML when the object is ready.
    // In C++ call it yourself after setDataDir().
    void open();

    void classBegin() override {}
    void componentComplete() override;

signals:
    void dataDirChanged();
    void notesChanged();
    void newestFirstChanged();
    void statusChanged();

private:
    void setStatus(const QString& text, bool error);
    void reloadNotes();
    QString jsonPath() const;

    QString m_dataDir;
    QString m_resolvedDir;
    std::unique_ptr<QTemporaryDir> m_temporaryDir;
    SqliteNoteStore m_database;
    std::unique_ptr<Preferences> m_preferences;
    std::vector<notes::Note> m_notes;
    QString m_status;
    bool m_hasError = false;
    bool m_open = false;
};
```

#### `backend/preferences.cpp`

```cpp
#include "backend/preferences.hpp"

Preferences::Preferences(const QString& path)
    : m_settings{path, QSettings::IniFormat}
{
}

bool Preferences::newestFirst() const
{
    // The second argument is the default for a key that is not saved yet.
    return m_settings.value(QStringLiteral("view/newestFirst"), true).toBool();
}

void Preferences::setNewestFirst(bool value)
{
    m_settings.setValue(QStringLiteral("view/newestFirst"), value);
    m_settings.sync();  // write now, so nothing is lost if the program crashes
}

QString Preferences::problem()
{
    switch (m_settings.status()) {
    case QSettings::NoError:
        return {};
    case QSettings::AccessError:
        return QStringLiteral("The settings file cannot be read or written");
    case QSettings::FormatError:
        return QStringLiteral("The settings file is damaged");
    }
    return QStringLiteral("Unknown settings problem");
}
```

#### `backend/preferences.hpp`

```cpp
#pragma once

// User preferences in an INI file, with QSettings. QSettings is meant for
// small values such as options and window positions, not for documents.

#include <QSettings>
#include <QString>

class Preferences {
public:
    explicit Preferences(const QString& path);

    bool newestFirst() const;
    void setNewestFirst(bool value);

    // Empty when everything is fine, else a text that says what is wrong.
    QString problem();

private:
    QSettings m_settings;
};
```

#### `backend/sqlite_store.cpp`

```cpp
#include "backend/sqlite_store.hpp"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

#include <atomic>

namespace {

QString nextConnectionName()
{
    // Every connection needs its own name. Without it, a second store would
    // silently reuse the connection of the first.
    static std::atomic<int> counter{0};
    return QStringLiteral("notes_store_%1").arg(counter.fetch_add(1));
}

QString errorText(const QSqlQuery& query)
{
    return query.lastError().text();
}

}  // namespace

SqliteNoteStore::SqliteNoteStore()
    : m_connection{nextConnectionName()}
{
}

SqliteNoteStore::~SqliteNoteStore()
{
    close();
}

void SqliteNoteStore::close()
{
    if (!QSqlDatabase::contains(m_connection)) {
        return;
    }
    {
        // The QSqlDatabase value must be gone before removeDatabase().
        QSqlDatabase db = QSqlDatabase::database(m_connection, false);
        if (db.isOpen()) {
            db.close();
        }
    }
    QSqlDatabase::removeDatabase(m_connection);
}

std::expected<void, QString> SqliteNoteStore::open(const QString& path)
{
    close();
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
        db.setDatabaseName(path);
        if (!db.open()) {
            return std::unexpected{QStringLiteral("Cannot open the database: %1").arg(db.lastError().text())};
        }
        QSqlQuery query{db};
        const bool ok = query.exec(QStringLiteral(
            "CREATE TABLE IF NOT EXISTS notes ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "title TEXT NOT NULL, body TEXT NOT NULL, created INTEGER NOT NULL)"));
        if (!ok) {
            return std::unexpected{QStringLiteral("Cannot create the table: %1").arg(errorText(query))};
        }
    }
    return {};
}

std::expected<std::int64_t, QString> SqliteNoteStore::add(const notes::Note& note)
{
    if (!notes::isValid(note)) {
        return std::unexpected{QStringLiteral("A note needs a title")};
    }
    QSqlQuery query{QSqlDatabase::database(m_connection, false)};
    query.prepare(QStringLiteral("INSERT INTO notes (title, body, created) VALUES (?, ?, ?)"));
    // Values are bound, never pasted into the SQL text. A title like  '); DROP TABLE notes; --
    // is just text.
    query.addBindValue(QString::fromStdString(note.title));
    query.addBindValue(QString::fromStdString(note.body));
    query.addBindValue(static_cast<qint64>(note.created));
    if (!query.exec()) {
        return std::unexpected{QStringLiteral("Cannot add the note: %1").arg(errorText(query))};
    }
    return query.lastInsertId().toLongLong();
}

std::expected<void, QString> SqliteNoteStore::remove(std::int64_t id)
{
    QSqlQuery query{QSqlDatabase::database(m_connection, false)};
    query.prepare(QStringLiteral("DELETE FROM notes WHERE id = ?"));
    query.addBindValue(static_cast<qint64>(id));
    if (!query.exec()) {
        return std::unexpected{QStringLiteral("Cannot remove the note: %1").arg(errorText(query))};
    }
    return {};
}

std::expected<std::vector<notes::Note>, QString> SqliteNoteStore::all() const
{
    QSqlQuery query{QSqlDatabase::database(m_connection, false)};
    if (!query.exec(QStringLiteral("SELECT id, title, body, created FROM notes ORDER BY id"))) {
        return std::unexpected{QStringLiteral("Cannot read the notes: %1").arg(errorText(query))};
    }
    std::vector<notes::Note> result;
    while (query.next()) {
        result.push_back({query.value(0).toLongLong(), query.value(1).toString().toStdString(),
                          query.value(2).toString().toStdString(), query.value(3).toLongLong()});
    }
    return result;
}

std::expected<void, QString> SqliteNoteStore::replaceAll(const std::vector<notes::Note>& list)
{
    QSqlDatabase db = QSqlDatabase::database(m_connection, false);
    if (!db.transaction()) {
        return std::unexpected{QStringLiteral("Cannot start a transaction: %1").arg(db.lastError().text())};
    }
    {
        QSqlQuery clear{db};
        if (!clear.exec(QStringLiteral("DELETE FROM notes"))) {
            db.rollback();
            return std::unexpected{QStringLiteral("Cannot clear the notes: %1").arg(errorText(clear))};
        }
    }
    for (const notes::Note& note : list) {
        if (!notes::isValid(note)) {
            db.rollback();
            return std::unexpected{QStringLiteral("A note needs a title")};
        }
        QSqlQuery insert{db};
        insert.prepare(QStringLiteral("INSERT INTO notes (title, body, created) VALUES (?, ?, ?)"));
        insert.addBindValue(QString::fromStdString(note.title));
        insert.addBindValue(QString::fromStdString(note.body));
        insert.addBindValue(static_cast<qint64>(note.created));
        if (!insert.exec()) {
            db.rollback();
            return std::unexpected{QStringLiteral("Cannot add a note: %1").arg(errorText(insert))};
        }
    }
    if (!db.commit()) {
        return std::unexpected{QStringLiteral("Cannot save the changes: %1").arg(db.lastError().text())};
    }
    return {};
}
```

#### `backend/sqlite_store.hpp`

```cpp
#pragma once

// Notes in an SQLite database, through Qt SQL. The class owns its database
// connection and removes it again in the destructor.

#include "core/note.hpp"

#include <QString>

#include <cstdint>
#include <expected>
#include <vector>

class SqliteNoteStore {
public:
    SqliteNoteStore();
    ~SqliteNoteStore();
    SqliteNoteStore(const SqliteNoteStore&) = delete;
    SqliteNoteStore& operator=(const SqliteNoteStore&) = delete;

    // Opens (and creates) the database file and the table.
    std::expected<void, QString> open(const QString& path);

    // Returns the new id.
    std::expected<std::int64_t, QString> add(const notes::Note& note);
    std::expected<void, QString> remove(std::int64_t id);
    std::expected<std::vector<notes::Note>, QString> all() const;
    // Replaces all notes in one transaction: either all of it happens or none.
    std::expected<void, QString> replaceAll(const std::vector<notes::Note>& list);

private:
    void close();

    QString m_connection;
};
```

#### `core/note.cpp`

```cpp
#include "core/note.hpp"

#include <algorithm>

namespace notes {

bool isValid(const Note& note)
{
    return std::ranges::any_of(note.title, [](char c) { return c != ' ' && c != '\t' && c != '\n'; });
}

void sortNotes(std::vector<Note>& list, bool newestFirst)
{
    // Equal times fall back to the id, so the order is always the same.
    std::ranges::sort(list, [newestFirst](const Note& a, const Note& b) {
        if (a.created != b.created) {
            return newestFirst ? a.created > b.created : a.created < b.created;
        }
        return newestFirst ? a.id > b.id : a.id < b.id;
    });
}

}  // namespace notes
```

#### `core/note.hpp`

```cpp
#pragma once

// A note and the rules about notes, in plain C++23. No Qt.

#include <cstdint>
#include <string>
#include <vector>

namespace notes {

struct Note {
    std::int64_t id = 0;
    std::string title;
    std::string body;
    std::int64_t created = 0;  // seconds since 1970
};

// A note needs a title that is not only spaces.
bool isValid(const Note& note);

void sortNotes(std::vector<Note>& list, bool newestFirst);

}  // namespace notes
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 680
    height: 620
    visible: true
    title: qsTr("Saving data")
    color: Theme.background

    NotesViewModel {
        id: viewModel
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Notes")

        TextField {
            id: titleField

            objectName: "titleField"
            Layout.fillWidth: true
            placeholderText: qsTr("Title")
        }

        TextField {
            id: bodyField

            objectName: "bodyField"
            Layout.fillWidth: true
            placeholderText: qsTr("Text")
        }

        RowLayout {
            Layout.fillWidth: true

            AppButton {
                objectName: "addButton"
                text: qsTr("Add note")
                onClicked: {
                    if (viewModel.addNote(titleField.text, bodyField.text)) {
                        titleField.clear()
                        bodyField.clear()
                    }
                }
            }

            CheckBox {
                objectName: "newestBox"
                text: qsTr("Newest first")
                checked: viewModel.newestFirst
                onToggled: viewModel.newestFirst = checked
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: viewModel.notes

            delegate: Rectangle {
                id: row

                required property var modelData

                width: list.width
                height: 60
                radius: Theme.radius
                color: Theme.background

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8

                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true

                        AppLabel {
                            text: row.modelData.title
                            font.bold: true
                        }
                        AppLabel {
                            text: row.modelData.created + "  " + row.modelData.body
                            muted: true
                            elide: Text.ElideRight
                            wrapMode: Text.NoWrap
                        }
                    }

                    AppButton {
                        objectName: "removeButton"
                        text: qsTr("Remove")
                        onClicked: viewModel.removeNote(row.modelData.id)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppButton {
                objectName: "exportButton"
                text: qsTr("Export JSON")
                onClicked: viewModel.exportJson()
            }

            AppButton {
                objectName: "importButton"
                text: qsTr("Import JSON")
                onClicked: viewModel.importJson()
            }
        }

        AppLabel {
            objectName: "statusLabel"
            text: viewModel.status
            color: viewModel.hasError ? Theme.warning : Theme.mutedText
        }
    }
}
```

#### `tests/json_store_test.cpp`

```cpp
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
```

#### `tests/note_test.cpp`

```cpp
// Note test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/note.hpp"

int main()
{
    TUTORIAL_CHECK(notes::isValid({1, "Title", "", 0}));
    TUTORIAL_CHECK(!notes::isValid({1, "", "text", 0}));
    TUTORIAL_CHECK(!notes::isValid({1, "  \t ", "text", 0}));

    std::vector<notes::Note> list{{1, "a", "", 100}, {2, "b", "", 300}, {3, "c", "", 200}, {4, "d", "", 300}};
    notes::sortNotes(list, true);
    TUTORIAL_CHECK(list[0].id == 4);  // same time as 2, higher id first
    TUTORIAL_CHECK(list[1].id == 2);
    TUTORIAL_CHECK(list[3].id == 1);

    notes::sortNotes(list, false);
    TUTORIAL_CHECK(list[0].id == 1);
    TUTORIAL_CHECK(list[3].id == 4);

    return tutorial::testResult();
}
```

#### `tests/notes_view_model_test.cpp`

```cpp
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
```

#### `tests/preferences_test.cpp`

```cpp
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
```

#### `tests/sqlite_store_test.cpp`

```cpp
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
```

#### `tests/tst_saving.qml`

```qml
import QtQuick
import QtTest
import Lesson14

TestCase {
    id: testCase

    name: "SavingData"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    // Every window of the test uses the temporary data folder, because the
    // environment variable of the test is ":temporary:".
    function test_add_list_and_remove() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        const status = findChild(window.contentItem, "statusLabel")
        compare(list.count, 0)

        findChild(window.contentItem, "titleField").text = "Milk"
        findChild(window.contentItem, "bodyField").text = "two bottles"
        findChild(window.contentItem, "addButton").clicked()
        compare(list.count, 1)
        compare(status.text, "1 note(s)")

        findChild(window.contentItem, "addButton").clicked()
        compare(status.text, "A note needs a title")

        tryVerify(function () { return findChild(list.contentItem, "removeButton") !== null })
        findChild(list.contentItem, "removeButton").clicked()
        compare(list.count, 0)
    }
}
```

## Reference

- Headers: `<QSettings>`, `<QJsonDocument>`, `<QSaveFile>`, `<QSqlDatabase>`, `<QSqlQuery>`, `<QStandardPaths>`, `<QTemporaryDir>`, `<expected>`
- Qt modules: Qt Core, Qt SQL (driver `QSQLITE`), Qt Qml, Qt Quick, Qt Test
- C++ standard: C++23 (`std::expected`, `std::ranges`)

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

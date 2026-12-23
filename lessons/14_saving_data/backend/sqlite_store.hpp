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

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

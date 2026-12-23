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

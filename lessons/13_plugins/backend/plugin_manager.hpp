#pragma once

// Finds the plugins in a folder, loads them and offers them to QML. The
// manager works with TextFilterInterface only, so a new plugin file in the
// folder is used without changing or rebuilding the program.

#include "backend/text_filter_interface.hpp"

#include <QObject>
#include <QPluginLoader>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <vector>

class PluginManager : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString pluginDir READ pluginDir WRITE setPluginDir NOTIFY pluginDirChanged)
    Q_PROPERTY(QStringList names READ names NOTIFY pluginsChanged)
    Q_PROPERTY(QStringList errors READ errors NOTIFY pluginsChanged)

public:
    explicit PluginManager(QObject* parent = nullptr);
    ~PluginManager() override;

    QString pluginDir() const;
    void setPluginDir(const QString& dir);
    QStringList names() const;
    QStringList errors() const;

    Q_INVOKABLE void reload();
    // Runs the plugin with this name. An unknown name returns the text unchanged.
    Q_INVOKABLE QString apply(const QString& name, const QString& text) const;

signals:
    void pluginDirChanged();
    void pluginsChanged();

private:
    struct Entry {
        std::unique_ptr<QPluginLoader> loader;
        TextFilterInterface* filter = nullptr;
        QString name;
    };

    void unloadAll();

    QString m_pluginDir;
    std::vector<Entry> m_entries;
    QStringList m_errors;
};

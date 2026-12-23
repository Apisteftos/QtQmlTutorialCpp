#include "backend/plugin_manager.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QLibrary>

#include <algorithm>

PluginManager::PluginManager(QObject* parent)
    : QObject{parent}
{
    // The environment variable lets tests and special installs choose the folder.
    m_pluginDir = qEnvironmentVariable(
        "TUTORIAL_PLUGIN_DIR",
        QCoreApplication::applicationDirPath() + QStringLiteral("/../plugins/lesson13"));
    reload();
}

PluginManager::~PluginManager()
{
    unloadAll();
}

QString PluginManager::pluginDir() const
{
    return m_pluginDir;
}

void PluginManager::setPluginDir(const QString& dir)
{
    if (m_pluginDir == dir) {
        return;
    }
    m_pluginDir = dir;
    emit pluginDirChanged();
    reload();
}

QStringList PluginManager::names() const
{
    QStringList result;
    for (const Entry& entry : m_entries) {
        result.append(entry.name);
    }
    return result;
}

QStringList PluginManager::errors() const
{
    return m_errors;
}

void PluginManager::unloadAll()
{
    // Forget the pointers before the libraries are unloaded.
    for (Entry& entry : m_entries) {
        entry.filter = nullptr;
        entry.loader->unload();
    }
    m_entries.clear();
}

void PluginManager::reload()
{
    unloadAll();
    m_errors.clear();

    const QDir dir{m_pluginDir};
    const QStringList files = dir.entryList(QDir::Files, QDir::Name);
    for (const QString& file : files) {
        if (!QLibrary::isLibrary(file)) {
            continue;
        }
        auto loader = std::make_unique<QPluginLoader>(dir.absoluteFilePath(file));
        QObject* root = loader->instance();
        if (root == nullptr) {
            m_errors.append(file + QStringLiteral(": ") + loader->errorString());
            continue;
        }
        auto* filter = qobject_cast<TextFilterInterface*>(root);
        if (filter == nullptr) {
            m_errors.append(file + QStringLiteral(": not a text filter plugin"));
            loader->unload();
            continue;
        }
        m_entries.push_back({std::move(loader), filter, filter->name()});
    }

    std::ranges::sort(m_entries, {}, &Entry::name);
    emit pluginsChanged();
}

QString PluginManager::apply(const QString& name, const QString& text) const
{
    for (const Entry& entry : m_entries) {
        if (entry.name == name) {
            return entry.filter->apply(text);
        }
    }
    return text;
}

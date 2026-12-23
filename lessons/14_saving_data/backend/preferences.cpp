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

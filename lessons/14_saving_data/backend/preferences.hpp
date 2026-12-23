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

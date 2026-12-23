#pragma once

// Loads the translation of the chosen language and tells the QML engine to
// evaluate every qsTr() again. The translations are compiled into the
// program from the .ts files.

#include <QObject>
#include <QStringList>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

class LanguageManager : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QStringList languages READ languages CONSTANT)

public:
    explicit LanguageManager(QObject* parent = nullptr);
    ~LanguageManager() override;

    QString language() const;
    // Accepts one of languages(). Other codes are ignored.
    void setLanguage(const QString& code);
    QStringList languages() const;

signals:
    void languageChanged();

private:
    bool load(const QString& code);

    QTranslator m_translator;
    QString m_language;
};

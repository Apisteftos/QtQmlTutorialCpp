#include "backend/language_manager.hpp"

#include <QCoreApplication>
#include <QQmlEngine>

LanguageManager::LanguageManager(QObject* parent)
    : QObject{parent}
{
    setLanguage(QStringLiteral("en"));
}

LanguageManager::~LanguageManager()
{
    QCoreApplication::removeTranslator(&m_translator);
}

QString LanguageManager::language() const
{
    return m_language;
}

QStringList LanguageManager::languages() const
{
    return {QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("el")};
}

bool LanguageManager::load(const QString& code)
{
    QCoreApplication::removeTranslator(&m_translator);
    if (!m_translator.load(QStringLiteral(":/i18n/lesson08_%1.qm").arg(code))) {
        return false;
    }
    return QCoreApplication::installTranslator(&m_translator);
}

void LanguageManager::setLanguage(const QString& code)
{
    if (code == m_language || !languages().contains(code)) {
        return;
    }
    if (!load(code)) {
        qWarning("The translation for \"%s\" could not be loaded", qPrintable(code));
        return;
    }
    m_language = code;
    // QML does not notice a new translator by itself.
    if (QQmlEngine* engine = qmlEngine(this)) {
        engine->retranslate();
    }
    emit languageChanged();
}

#include "backend/log_center.hpp"

#include <QLoggingCategory>
#include <QMetaObject>

#include <atomic>

namespace {

// A message handler is called from whatever thread logs, and it is a plain
// function, so it needs a global pointer to its object.
std::atomic<LogCenter*> activeCenter{nullptr};
QtMessageHandler previousHandler = nullptr;

constexpr int maxMessages = 200;

const char* levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return "debug";
    case QtInfoMsg:
        return "info";
    case QtWarningMsg:
        return "warning";
    case QtCriticalMsg:
        return "critical";
    case QtFatalMsg:
        return "fatal";
    }
    return "?";
}

void handler(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (LogCenter* center = activeCenter.load()) {
        const QString line = QStringLiteral("[%1] %2: %3")
                                 .arg(QString::fromLatin1(context.category),
                                      QString::fromLatin1(levelName(type)), message);
        // Never touch the object directly: the message may come from another thread.
        // The object is the context of the call: if it is deleted first, the call is dropped.
        QMetaObject::invokeMethod(
            center, [center, line] { center->append(line); }, Qt::QueuedConnection);
    }
    if (previousHandler) {
        previousHandler(type, context, message);
    }
}

}  // namespace

LogCenter::LogCenter(QObject* parent)
    : QObject{parent}
{
    activeCenter.store(this);
    previousHandler = qInstallMessageHandler(handler);
    applyRules();
}

LogCenter::~LogCenter()
{
    activeCenter.store(nullptr);
    qInstallMessageHandler(previousHandler);
}

QStringList LogCenter::messages() const
{
    return m_messages;
}

void LogCenter::append(const QString& line)
{
    m_messages.append(line);
    if (m_messages.size() > maxMessages) {
        m_messages.removeFirst();
    }
    emit messagesChanged();
}

void LogCenter::clear()
{
    m_messages.clear();
    emit messagesChanged();
}

bool LogCenter::sensorDebug() const
{
    return m_sensorDebug;
}

void LogCenter::setSensorDebug(bool on)
{
    if (m_sensorDebug == on) {
        return;
    }
    m_sensorDebug = on;
    applyRules();
    emit rulesChanged();
}

bool LogCenter::uiDebug() const
{
    return m_uiDebug;
}

void LogCenter::setUiDebug(bool on)
{
    if (m_uiDebug == on) {
        return;
    }
    m_uiDebug = on;
    applyRules();
    emit rulesChanged();
}

void LogCenter::applyRules()
{
    // Filter rules replace each other, so both categories are set together.
    QLoggingCategory::setFilterRules(QStringLiteral("lesson15.sensor.debug=%1\nlesson15.ui.debug=%2")
                                         .arg(m_sensorDebug ? "true" : "false", m_uiDebug ? "true" : "false"));
}

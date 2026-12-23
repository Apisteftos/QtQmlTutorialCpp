#pragma once

// Collects every message of qDebug(), qInfo(), qWarning() and console.log()
// in a list that QML can show. It installs a message handler and passes each
// message on to the handler that was there before, so the terminal still
// gets its output.

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class LogCenter : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QStringList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(bool sensorDebug READ sensorDebug WRITE setSensorDebug NOTIFY rulesChanged)
    Q_PROPERTY(bool uiDebug READ uiDebug WRITE setUiDebug NOTIFY rulesChanged)

public:
    explicit LogCenter(QObject* parent = nullptr);
    ~LogCenter() override;

    QStringList messages() const;
    bool sensorDebug() const;
    void setSensorDebug(bool on);
    bool uiDebug() const;
    void setUiDebug(bool on);

    Q_INVOKABLE void clear();
    // Adds one line. The message handler calls this on the thread of the object.
    void append(const QString& line);

signals:
    void messagesChanged();
    void rulesChanged();

private:
    void applyRules();

    QStringList m_messages;
    bool m_sensorDebug = false;
    bool m_uiDebug = false;
};

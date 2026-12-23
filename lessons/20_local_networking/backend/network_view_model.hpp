#pragma once

// The view model for the network lesson. It owns one server and one client,
// both on 127.0.0.1, and keeps a short log of what happens.

#include "backend/line_client.hpp"
#include "backend/line_server.hpp"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class NetworkViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool serverListening READ serverListening NOTIFY serverChanged)
    Q_PROPERTY(int serverPort READ serverPort NOTIFY serverChanged)
    Q_PROPERTY(int serverClients READ serverClients NOTIFY serverChanged)
    Q_PROPERTY(bool clientConnected READ clientConnected NOTIFY clientChanged)
    Q_PROPERTY(QStringList log READ log NOTIFY logChanged)

public:
    explicit NetworkViewModel(QObject* parent = nullptr);
    ~NetworkViewModel() override;

    bool serverListening() const;
    int serverPort() const;
    int serverClients() const;
    bool clientConnected() const;
    QStringList log() const;

    Q_INVOKABLE void startServer();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE void connectClient();
    // Connects to a port where nobody listens, to show how an error arrives.
    Q_INVOKABLE void connectToClosedPort();
    Q_INVOKABLE void disconnectClient();
    Q_INVOKABLE void send(const QString& text);

signals:
    void serverChanged();
    void clientChanged();
    void logChanged();

private:
    void addLog(const QString& line);

    // Members are destroyed in the opposite order. The log is declared first, so it
    // is destroyed last, and the server and the client never see a missing log.
    QStringList m_log;
    LineServer m_server;
    LineClient m_client;
};

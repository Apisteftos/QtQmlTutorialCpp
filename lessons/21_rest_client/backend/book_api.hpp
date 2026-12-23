#pragma once

// The REST client. One request at a time: a new request cancels the running one.
// Every way a request can end (success, HTTP error, no connection, timeout,
// cancel, bad JSON) arrives as one ApiResult in the signal finished().

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QUrl>

struct ApiResult {
    enum class Kind { Ok, HttpError, NetworkError, Timeout, Cancelled, BadJson };

    Kind kind = Kind::Ok;
    int tag = 0;          // the number the caller gave to the request
    int httpStatus = 0;   // 0 when there was no answer
    QString message;      // readable text for the user, empty on success
    QJsonDocument json;   // the answer, when it is valid JSON

    bool ok() const { return kind == Kind::Ok; }
};
Q_DECLARE_METATYPE(ApiResult)

class BookApi : public QObject {
    Q_OBJECT

public:
    explicit BookApi(QObject* parent = nullptr);

    void setBaseUrl(const QUrl& url) { m_baseUrl = url; }
    // The time for a whole request. After it, the request is cancelled as a timeout.
    void setTimeout(int milliseconds) { m_timeoutMs = milliseconds; }
    int timeout() const { return m_timeoutMs; }

    void get(const QString& path, int tag = 0);
    void post(const QString& path, const QJsonObject& body, int tag = 0);
    // Cancels the running request. Its result arrives as Kind::Cancelled.
    void cancel();
    bool busy() const { return !m_reply.isNull(); }

signals:
    void busyChanged();
    void finished(const ApiResult& result);

private:
    QNetworkRequest makeRequest(const QString& path) const;
    void watch(QNetworkReply* reply, int tag);
    void onFinished(QNetworkReply* reply, int tag);

    QNetworkAccessManager m_manager;
    QPointer<QNetworkReply> m_reply;
    QTimer m_timer;
    QUrl m_baseUrl;
    int m_timeoutMs = 1000;
    bool m_timedOut = false;
};

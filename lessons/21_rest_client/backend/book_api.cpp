#include "backend/book_api.hpp"

#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>

BookApi::BookApi(QObject* parent)
    : QObject{parent}
{
    qRegisterMetaType<ApiResult>();
    // Qt reports a timeout of its own as "cancelled", so the client keeps its own
    // timer and remembers that it was the reason.
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_timedOut = true;
        cancel();
    });
}

QNetworkRequest BookApi::makeRequest(const QString& path) const
{
    QUrl url = m_baseUrl;
    url.setPath(path);
    QNetworkRequest request{url};
    request.setRawHeader("Accept", "application/json");
    return request;
}

void BookApi::get(const QString& path, int tag)
{
    cancel();
    watch(m_manager.get(makeRequest(path)), tag);
}

void BookApi::post(const QString& path, const QJsonObject& body, int tag)
{
    cancel();
    QNetworkRequest request = makeRequest(path);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    watch(m_manager.post(request, QJsonDocument{body}.toJson(QJsonDocument::Compact)), tag);
}

void BookApi::cancel()
{
    if (m_reply) {
        m_reply->abort();  // finished() of the reply is sent at once
    }
}

void BookApi::watch(QNetworkReply* reply, int tag)
{
    m_reply = reply;
    m_timedOut = false;
    m_timer.start(m_timeoutMs);  // a server that never answers must not keep the request for ever
    connect(reply, &QNetworkReply::finished, this, [this, reply, tag] { onFinished(reply, tag); });
    emit busyChanged();
}

void BookApi::onFinished(QNetworkReply* reply, int tag)
{
    reply->deleteLater();  // never delete a reply inside its own signal
    if (m_reply == reply) {
        m_timer.stop();
        m_reply.clear();
        emit busyChanged();
    }

    ApiResult result;
    result.tag = tag;
    result.httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll();

    // An answer of the server may say what went wrong: {"error": "..."}.
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    const bool jsonOk = parseError.error == QJsonParseError::NoError;

    switch (reply->error()) {
    case QNetworkReply::NoError:
        if (!jsonOk) {
            result.kind = ApiResult::Kind::BadJson;
            result.message = tr("The answer is not valid JSON (%1)").arg(parseError.errorString());
        } else {
            result.json = document;
        }
        break;
    case QNetworkReply::OperationCanceledError:
    case QNetworkReply::TimeoutError:
        if (m_timedOut) {
            result.kind = ApiResult::Kind::Timeout;
            result.message = tr("The server did not answer in time");
        } else {
            result.kind = ApiResult::Kind::Cancelled;
            result.message = tr("The request was cancelled");
        }
        break;
    default:
        if (result.httpStatus > 0) {
            result.kind = ApiResult::Kind::HttpError;
            const QString reason = jsonOk && document.isObject() ? document.object().value(QLatin1String("error")).toString()
                                                                 : QString{};
            result.message = tr("The server answered %1: %2")
                                 .arg(result.httpStatus)
                                 .arg(reason.isEmpty() ? reply->errorString() : reason);
        } else {
            result.kind = ApiResult::Kind::NetworkError;
            result.message = tr("Could not reach the server (%1)").arg(reply->errorString());
        }
        break;
    }
    emit finished(result);
}

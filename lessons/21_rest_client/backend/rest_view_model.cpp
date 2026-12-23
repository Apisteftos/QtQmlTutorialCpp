#include "backend/rest_view_model.hpp"

#include <QJsonArray>

RestViewModel::RestViewModel(QObject* parent)
    : QObject{parent}
{
    m_server.setSlowDelay(m_slowDelay);
    startServer();
    m_api.setTimeout(1000);
    connect(&m_api, &BookApi::finished, this, &RestViewModel::onFinished);
    connect(&m_api, &BookApi::busyChanged, this, &RestViewModel::busyChanged);
    setStatus(tr("Ready"), false);
}

RestViewModel::~RestViewModel()
{
    // Cancelling sends signals. Nobody is listening to them any more.
    m_api.disconnect(this);
    m_api.cancel();
}

bool RestViewModel::busy() const
{
    return m_api.busy();
}

QString RestViewModel::status() const
{
    return m_status;
}

bool RestViewModel::failed() const
{
    return m_failed;
}

QStringList RestViewModel::books() const
{
    return m_books;
}

bool RestViewModel::serverRunning() const
{
    return m_server.isListening();
}

int RestViewModel::timeout() const
{
    return m_api.timeout();
}

void RestViewModel::setTimeout(int milliseconds)
{
    m_api.setTimeout(milliseconds);
    emit settingsChanged();
}

int RestViewModel::slowDelay() const
{
    return m_slowDelay;
}

void RestViewModel::setSlowDelay(int milliseconds)
{
    m_slowDelay = milliseconds;
    m_server.setSlowDelay(milliseconds);
    emit settingsChanged();
}

void RestViewModel::loadBooks()
{
    setStatus(tr("Loading the books..."), false);
    m_api.get(QStringLiteral("/books"), ListBooks);
}

void RestViewModel::addBook(const QString& title)
{
    setStatus(tr("Adding \"%1\"...").arg(title), false);
    QJsonObject body;
    body.insert(QStringLiteral("title"), title);
    m_api.post(QStringLiteral("/books"), body, AddBook);
}

void RestViewModel::loadMissingBook()
{
    setStatus(tr("Loading book 99..."), false);
    m_api.get(QStringLiteral("/books/99"), Other);
}

void RestViewModel::loadSlow()
{
    setStatus(tr("Waiting for a slow answer..."), false);
    m_api.get(QStringLiteral("/slow"), Other);
}

void RestViewModel::loadFailing()
{
    setStatus(tr("Asking for an error..."), false);
    m_api.get(QStringLiteral("/fail"), Other);
}

void RestViewModel::loadGarbage()
{
    setStatus(tr("Asking for an answer that is not JSON..."), false);
    m_api.get(QStringLiteral("/garbage"), Other);
}

void RestViewModel::cancel()
{
    m_api.cancel();
}

void RestViewModel::stopServer()
{
    m_server.close();
    emit serverChanged();
}

void RestViewModel::startServer()
{
    if (!m_server.listen()) {
        setStatus(tr("The stub server could not start"), true);
        return;
    }
    m_api.setBaseUrl(m_server.baseUrl());
    emit serverChanged();
}

void RestViewModel::onFinished(const ApiResult& result)
{
    if (!result.ok()) {
        // A cancelled request is the wish of the user, not an error to show in red.
        setStatus(result.message, result.kind != ApiResult::Kind::Cancelled);
        return;
    }

    switch (result.tag) {
    case ListBooks: {
        m_books.clear();
        const QJsonArray list = result.json.array();
        for (const QJsonValue& value : list) {
            m_books.append(describe(value.toObject()));
        }
        emit booksChanged();
        setStatus(tr("Loaded %n book(s)", nullptr, static_cast<int>(m_books.size())), false);
        break;
    }
    case AddBook: {
        const QJsonObject book = result.json.object();
        m_books.append(describe(book));
        emit booksChanged();
        setStatus(tr("Added: %1").arg(book.value(QLatin1String("title")).toString()), false);
        break;
    }
    default:
        setStatus(tr("The server answered %1").arg(result.httpStatus), false);
        break;
    }
}

void RestViewModel::setStatus(const QString& text, bool failed)
{
    m_status = text;
    m_failed = failed;
    emit statusChanged();
}

QString RestViewModel::describe(const QJsonObject& book)
{
    return QStringLiteral("%1: %2").arg(book.value(QLatin1String("id")).toInt()).arg(book.value(QLatin1String("title")).toString());
}

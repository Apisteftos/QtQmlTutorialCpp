#pragma once

// The view model of the REST lesson. It starts the stub server, connects the
// client to it and turns every ApiResult into a status text and a list of books.

#include "backend/book_api.hpp"
#include "backend/stub_server.hpp"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class RestViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY statusChanged)
    Q_PROPERTY(QStringList books READ books NOTIFY booksChanged)
    Q_PROPERTY(bool serverRunning READ serverRunning NOTIFY serverChanged)
    Q_PROPERTY(int timeout READ timeout WRITE setTimeout NOTIFY settingsChanged)
    Q_PROPERTY(int slowDelay READ slowDelay WRITE setSlowDelay NOTIFY settingsChanged)

public:
    explicit RestViewModel(QObject* parent = nullptr);
    ~RestViewModel() override;

    bool busy() const;
    QString status() const;
    bool failed() const;
    QStringList books() const;
    bool serverRunning() const;
    int timeout() const;
    void setTimeout(int milliseconds);
    int slowDelay() const;
    void setSlowDelay(int milliseconds);

    Q_INVOKABLE void loadBooks();
    Q_INVOKABLE void addBook(const QString& title);
    Q_INVOKABLE void loadMissingBook();
    Q_INVOKABLE void loadSlow();
    Q_INVOKABLE void loadFailing();
    Q_INVOKABLE void loadGarbage();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void stopServer();
    Q_INVOKABLE void startServer();

signals:
    void busyChanged();
    void statusChanged();
    void booksChanged();
    void serverChanged();
    void settingsChanged();

private:
    // What the answer of a request is used for.
    enum Tag { ListBooks = 1, AddBook, Other };

    void onFinished(const ApiResult& result);
    void setStatus(const QString& text, bool failed);
    static QString describe(const QJsonObject& book);

    QStringList m_books;
    QString m_status;
    bool m_failed = false;
    int m_slowDelay = 3000;
    StubServer m_server;
    BookApi m_api;
};

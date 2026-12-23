#pragma once

// Counts primes with Qt Concurrent. The work is cut into chunks and spread
// over a thread pool. QFutureWatcher reports progress and the end as signals
// in the GUI thread, so no mutex and no queued call is written by hand.

#include <QElapsedTimer>
#include <QFuture>
#include <QFutureWatcher>
#include <QObject>
#include <QThreadPool>
#include <QtQml/qqmlregistration.h>

class CountViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(qulonglong result READ result NOTIFY finished)
    Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY finished)
    Q_PROPERTY(bool canceled READ canceled NOTIFY finished)
    Q_PROPERTY(int threadCount READ threadCount CONSTANT)

public:
    explicit CountViewModel(QObject* parent = nullptr);
    ~CountViewModel() override;

    bool busy() const;
    double progress() const;
    qulonglong result() const;
    int elapsedMs() const;
    bool canceled() const;
    int threadCount() const;

    // Counts the primes below limit. With allCores false, one thread does everything.
    // Does nothing while a count is running.
    Q_INVOKABLE void start(qulonglong limit, bool allCores);
    Q_INVOKABLE void cancel();

signals:
    void busyChanged();
    void progressChanged();
    void finished();

private:
    void onFinished();

    QThreadPool m_singleThread;
    QFutureWatcher<quint64> m_watcher;
    QElapsedTimer m_timer;
    qulonglong m_result = 0;
    int m_elapsedMs = 0;
    bool m_canceled = false;
};

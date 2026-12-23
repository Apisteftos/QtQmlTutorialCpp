#pragma once

// The view model for the prime search. The worker thread never touches this
// object directly. It only posts a queued call, which runs on the thread of the
// view model (the GUI thread). A timer reads the numbers of the search.

#include "core/prime_search.hpp"

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class PrimeViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(qulonglong checked READ checked NOTIFY progressChanged)
    Q_PROPERTY(qulonglong primeCount READ primeCount NOTIFY progressChanged)
    Q_PROPERTY(qulonglong lastPrime READ lastPrime NOTIFY progressChanged)
    Q_PROPERTY(QStringList recentPrimes READ recentPrimes NOTIFY progressChanged)

public:
    explicit PrimeViewModel(QObject* parent = nullptr);
    ~PrimeViewModel() override;

    bool running() const;
    bool paused() const;
    qulonglong checked() const;
    qulonglong primeCount() const;
    qulonglong lastPrime() const;
    QStringList recentPrimes() const;

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();

signals:
    void stateChanged();
    void progressChanged();

private:
    void refresh();
    void onPrimeFound(quint64 prime);

    QTimer m_timer;
    QStringList m_recent;
    primes::Snapshot m_snapshot;
    primes::PrimeSearch m_search;  // declared last: stopped first when destroyed
};

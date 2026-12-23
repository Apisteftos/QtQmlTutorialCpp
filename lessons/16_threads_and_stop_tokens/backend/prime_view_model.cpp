#include "backend/prime_view_model.hpp"

#include <QMetaObject>

namespace {
constexpr int recentCount = 8;
}

PrimeViewModel::PrimeViewModel(QObject* parent)
    : QObject{parent}
    , m_search{[this](std::uint64_t prime) {
        // This runs on the worker thread. The queued call runs later on the thread
        // of this object. The object is the "context": if it is deleted first, the
        // call is dropped and never runs.
        QMetaObject::invokeMethod(
            this, [this, prime] { onPrimeFound(prime); }, Qt::QueuedConnection);
    }}
{
    m_timer.setInterval(100);
    connect(&m_timer, &QTimer::timeout, this, &PrimeViewModel::refresh);
    m_timer.start();
}

PrimeViewModel::~PrimeViewModel()
{
    m_search.stop();
}

bool PrimeViewModel::running() const
{
    return m_snapshot.running;
}

bool PrimeViewModel::paused() const
{
    return m_snapshot.paused;
}

qulonglong PrimeViewModel::checked() const
{
    return m_snapshot.checked;
}

qulonglong PrimeViewModel::primeCount() const
{
    return m_snapshot.primeCount;
}

qulonglong PrimeViewModel::lastPrime() const
{
    return m_snapshot.lastPrime;
}

QStringList PrimeViewModel::recentPrimes() const
{
    return m_recent;
}

void PrimeViewModel::start()
{
    m_recent.clear();
    m_search.start();
    refresh();
}

void PrimeViewModel::stop()
{
    m_search.stop();
    refresh();
}

void PrimeViewModel::pause()
{
    m_search.pause();
    refresh();
}

void PrimeViewModel::resume()
{
    m_search.resume();
    refresh();
}

void PrimeViewModel::onPrimeFound(quint64 prime)
{
    m_recent.append(QString::number(prime));
    while (m_recent.size() > recentCount) {
        m_recent.removeFirst();
    }
}

void PrimeViewModel::refresh()
{
    const primes::Snapshot now = m_search.snapshot();
    const bool stateChangedNow = now.running != m_snapshot.running || now.paused != m_snapshot.paused;
    const bool progressChangedNow = now.checked != m_snapshot.checked || now.primeCount != m_snapshot.primeCount;
    m_snapshot = now;
    if (stateChangedNow) {
        emit stateChanged();
    }
    if (progressChangedNow) {
        emit progressChanged();
    }
}

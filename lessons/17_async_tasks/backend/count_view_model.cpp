#include "backend/count_view_model.hpp"

#include "core/prime_count.hpp"

#include <QtConcurrent>

namespace {
constexpr std::uint64_t chunkSize = 50'000;
}

CountViewModel::CountViewModel(QObject* parent)
    : QObject{parent}
{
    m_singleThread.setMaxThreadCount(1);
    connect(&m_watcher, &QFutureWatcherBase::progressValueChanged, this, &CountViewModel::progressChanged);
    connect(&m_watcher, &QFutureWatcherBase::finished, this, &CountViewModel::onFinished);
}

CountViewModel::~CountViewModel()
{
    // The tasks use nothing of this object, but the pool and the future must not
    // be destroyed while tasks are queued. Cancel the rest and wait for the running ones.
    m_watcher.cancel();
    m_watcher.waitForFinished();
}

bool CountViewModel::busy() const
{
    return m_watcher.isRunning();
}

double CountViewModel::progress() const
{
    const int maximum = m_watcher.progressMaximum();
    return maximum > 0 ? static_cast<double>(m_watcher.progressValue()) / maximum : 0.0;
}

qulonglong CountViewModel::result() const
{
    return m_result;
}

int CountViewModel::elapsedMs() const
{
    return m_elapsedMs;
}

bool CountViewModel::canceled() const
{
    return m_canceled;
}

int CountViewModel::threadCount() const
{
    return QThreadPool::globalInstance()->maxThreadCount();
}

void CountViewModel::start(qulonglong limit, bool allCores)
{
    if (busy()) {
        return;
    }
    const auto ranges = primecount::splitRange(limit, chunkSize);
    const QList<primecount::Range> chunks{ranges.begin(), ranges.end()};

    m_canceled = false;
    m_timer.start();

    // "mapped": call the first function for every chunk, on pool threads.
    // "reduced": add the partial results one by one. Qt calls the second function
    // for one result at a time, so the sum needs no lock.
    QThreadPool* pool = allCores ? QThreadPool::globalInstance() : &m_singleThread;
    QFuture<quint64> future = QtConcurrent::mappedReduced<quint64>(
        pool, chunks,
        [](const primecount::Range& range) -> quint64 { return primecount::countPrimes(range); },
        [](quint64& sum, quint64 part) { sum += part; });

    m_watcher.setFuture(future);
    emit busyChanged();
    emit progressChanged();
}

void CountViewModel::cancel()
{
    if (busy()) {
        // Chunks that have not started will not start. Running chunks end normally.
        m_watcher.cancel();
    }
}

void CountViewModel::onFinished()
{
    m_elapsedMs = static_cast<int>(m_timer.elapsed());
    m_canceled = m_watcher.isCanceled();
    if (!m_canceled) {
        m_result = m_watcher.result();
    }
    emit busyChanged();
    emit progressChanged();
    emit finished();
}

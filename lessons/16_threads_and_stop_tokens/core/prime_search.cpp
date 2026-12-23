#include "core/prime_search.hpp"

#include "common/core/worker.hpp"

#include <chrono>

namespace primes {

bool isPrime(std::uint64_t n)
{
    if (n < 2) {
        return false;
    }
    if (n % 2 == 0) {
        return n == 2;
    }
    for (std::uint64_t divisor = 3; divisor * divisor <= n; divisor += 2) {
        if (n % divisor == 0) {
            return false;
        }
    }
    return true;
}

PrimeSearch::PrimeSearch(FoundCallback onFound)
    : m_onFound{std::move(onFound)}
{
}

PrimeSearch::~PrimeSearch()
{
    stop();
}

void PrimeSearch::start()
{
    if (m_running.load()) {
        return;
    }
    stop();  // joins a thread that has already finished
    {
        std::scoped_lock lock{m_mutex};
        m_paused = false;
        m_primeCount = 0;
        m_lastPrime = 0;
    }
    m_checked.store(0);
    m_stopRequested.store(false);
    m_running.store(true);
    m_thread = std::jthread{[this](std::stop_token token) { run(token); }};
}

void PrimeSearch::stop()
{
    if (m_thread.joinable()) {
        m_thread.request_stop();  // also wakes the thread if it waits while paused
        m_thread.join();
    }
}

void PrimeSearch::pause()
{
    std::scoped_lock lock{m_mutex};
    m_paused = true;
}

void PrimeSearch::resume()
{
    {
        std::scoped_lock lock{m_mutex};
        m_paused = false;
    }
    m_resumed.notify_all();
}

Snapshot PrimeSearch::snapshot() const
{
    Snapshot result;
    {
        std::scoped_lock lock{m_mutex};
        result.primeCount = m_primeCount;
        result.lastPrime = m_lastPrime;
        result.paused = m_paused;
    }
    result.checked = m_checked.load();
    result.running = m_running.load();
    result.stopRequested = m_stopRequested.load();
    return result;
}

void PrimeSearch::run(std::stop_token token)
{
    // Runs at once when a stop is requested, in the thread that asks for it.
    std::stop_callback onStop{token, [this] { m_stopRequested.store(true); }};

    for (std::uint64_t n = 2; !token.stop_requested(); ++n) {
        {
            std::unique_lock lock{m_mutex};
            // Waits until resumed, or until a stop is requested (then it returns false).
            if (!m_resumed.wait(lock, token, [this] { return !m_paused; })) {
                break;
            }
        }

        const bool prime = isPrime(n);
        m_checked.store(n);
        if (prime) {
            {
                std::scoped_lock lock{m_mutex};
                ++m_primeCount;
                m_lastPrime = n;
            }
            if (m_onFound) {
                m_onFound(n);
            }
        }

        // A short sleep keeps the numbers readable and the CPU free. It ends
        // early when a stop is requested.
        if (n % 20 == 0 && !tutorial::sleepFor(token, std::chrono::milliseconds{2})) {
            break;
        }
    }
    m_running.store(false);
}

}  // namespace primes

#pragma once

// Searches for prime numbers on a background thread. Plain C++23, no Qt.
//
// Shows: std::jthread, std::stop_token, std::stop_callback, std::mutex with
// std::scoped_lock, std::condition_variable_any and std::atomic.

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>

namespace primes {

struct Snapshot {
    std::uint64_t checked = 0;      // the highest number tested so far
    std::uint64_t primeCount = 0;
    std::uint64_t lastPrime = 0;
    bool running = false;
    bool paused = false;
    bool stopRequested = false;
};

bool isPrime(std::uint64_t n);

class PrimeSearch {
public:
    // Called on the worker thread for every prime found. It must be quick and
    // must not touch anything that belongs to another thread.
    using FoundCallback = std::function<void(std::uint64_t prime)>;

    explicit PrimeSearch(FoundCallback onFound = {});
    // Stops the thread and waits for it.
    ~PrimeSearch();
    PrimeSearch(const PrimeSearch&) = delete;
    PrimeSearch& operator=(const PrimeSearch&) = delete;

    // Starts again from 2. Does nothing while the search is running.
    void start();
    // Requests the stop and waits until the thread has ended.
    void stop();
    void pause();
    void resume();

    // A consistent copy of the state. Safe to call from any thread.
    Snapshot snapshot() const;

private:
    void run(std::stop_token token);

    FoundCallback m_onFound;

    // The mutex protects the fields that must change together.
    mutable std::mutex m_mutex;
    std::condition_variable_any m_resumed;
    bool m_paused = false;
    std::uint64_t m_primeCount = 0;
    std::uint64_t m_lastPrime = 0;

    // Single values that are read often are atomic. No lock is needed.
    std::atomic<std::uint64_t> m_checked{0};
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};

    std::jthread m_thread;  // last member: it is destroyed (and joined) first
};

}  // namespace primes

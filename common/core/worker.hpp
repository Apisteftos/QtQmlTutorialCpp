#pragma once

// A background thread that stops cleanly.
// The task receives a std::stop_token and must return when a stop is requested.
// The destructor requests the stop and joins the thread.

#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stop_token>
#include <thread>
#include <utility>

namespace tutorial {

// Sleeps for `duration`, but wakes up early when a stop is requested.
// Returns false when the sleep was cut short by a stop request.
inline bool sleepFor(std::stop_token token, std::chrono::milliseconds duration)
{
    std::mutex mutex;
    std::condition_variable_any wakeUp;
    std::unique_lock lock{mutex};
    wakeUp.wait_for(lock, token, duration, [] { return false; });
    return !token.stop_requested();
}

class Worker {
public:
    using Task = std::function<void(std::stop_token)>;

    explicit Worker(Task task)
        : m_thread{[task = std::move(task)](std::stop_token token) { task(token); }}
    {
    }

    // Calls `action` every `period` until the worker is stopped.
    static Worker periodic(std::chrono::milliseconds period, std::function<void()> action)
    {
        return Worker{[period, action = std::move(action)](std::stop_token token) {
            while (!token.stop_requested()) {
                action();
                if (!sleepFor(token, period)) {
                    return;
                }
            }
        }};
    }

    void requestStop() { m_thread.request_stop(); }

    void stop()
    {
        m_thread.request_stop();
        if (m_thread.joinable()) {
            m_thread.join();
        }
    }

    bool stopRequested() const { return m_thread.get_stop_token().stop_requested(); }

private:
    std::jthread m_thread;
};

}  // namespace tutorial

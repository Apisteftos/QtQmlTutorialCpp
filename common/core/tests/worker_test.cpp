// Worker test
//
// Checks that a worker runs, that it stops on request and that sleepFor()
// wakes up early.

#include "common/core/test_support.hpp"
#include "common/core/worker.hpp"

#include <atomic>
#include <chrono>

int main()
{
    using std::chrono::milliseconds;
    using std::chrono::seconds;

    std::atomic<int> ticks{0};
    {
        auto worker = tutorial::Worker::periodic(milliseconds{5}, [&ticks] { ++ticks; });
        while (ticks.load() < 3) {
            std::this_thread::sleep_for(milliseconds{1});
        }
        worker.stop();
        TUTORIAL_CHECK(worker.stopRequested());
    }
    const int afterStop = ticks.load();
    std::this_thread::sleep_for(milliseconds{30});
    TUTORIAL_CHECK(ticks.load() == afterStop);

    // A task that would sleep for a minute must still stop quickly.
    const auto start = std::chrono::steady_clock::now();
    {
        tutorial::Worker worker{[](std::stop_token token) { tutorial::sleepFor(token, std::chrono::duration_cast<milliseconds>(seconds{60})); }};
        std::this_thread::sleep_for(milliseconds{20});
    }
    TUTORIAL_CHECK(std::chrono::steady_clock::now() - start < seconds{5});

    return tutorial::testResult();
}

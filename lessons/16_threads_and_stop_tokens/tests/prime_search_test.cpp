// PrimeSearch test
//
// Runs the real thread. Waits with a time limit, never with a fixed sleep that
// the result depends on.

#include "common/core/test_support.hpp"
#include "core/prime_search.hpp"

#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <vector>

namespace {

using std::chrono::milliseconds;

// Waits until the condition is true, or the time is over. Returns the condition.
template <typename Condition>
bool waitFor(Condition condition, milliseconds limit = milliseconds{5000})
{
    const auto end = std::chrono::steady_clock::now() + limit;
    while (!condition()) {
        if (std::chrono::steady_clock::now() > end) {
            return false;
        }
        std::this_thread::sleep_for(milliseconds{1});
    }
    return true;
}

}  // namespace

int main()
{
    TUTORIAL_CHECK(primes::isPrime(2));
    TUTORIAL_CHECK(primes::isPrime(97));
    TUTORIAL_CHECK(!primes::isPrime(1));
    TUTORIAL_CHECK(!primes::isPrime(91));  // 7 * 13

    // The callback runs on the worker thread. A mutex protects the vector that both threads use.
    std::mutex foundMutex;
    std::vector<std::uint64_t> found;
    {
        primes::PrimeSearch search{[&](std::uint64_t prime) {
            std::scoped_lock lock{foundMutex};
            found.push_back(prime);
        }};
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 10; }));
        TUTORIAL_CHECK(search.snapshot().running);

        // Paused: the numbers must stop moving.
        search.pause();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().paused; }));
        std::this_thread::sleep_for(milliseconds{30});  // let a number that was in flight finish
        const auto frozen = search.snapshot().checked;
        std::this_thread::sleep_for(milliseconds{50});
        TUTORIAL_CHECK(search.snapshot().checked == frozen);

        search.resume();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > frozen; }));

        // stop() returns only after the thread has ended.
        search.stop();
        const auto afterStop = search.snapshot();
        TUTORIAL_CHECK(!afterStop.running);
        TUTORIAL_CHECK(afterStop.stopRequested);  // set by the stop_callback
        std::this_thread::sleep_for(milliseconds{30});
        TUTORIAL_CHECK(search.snapshot().checked == afterStop.checked);
    }
    {
        std::scoped_lock lock{foundMutex};
        TUTORIAL_CHECK(found.size() >= 10);
        TUTORIAL_CHECK((std::vector<std::uint64_t>(found.begin(), found.begin() + 5)
                        == std::vector<std::uint64_t>{2, 3, 5, 7, 11}));
    }

    // A stop request must also end a search that is paused.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > 50; }));
        search.pause();
        const auto begin = std::chrono::steady_clock::now();
        search.stop();
        TUTORIAL_CHECK(std::chrono::steady_clock::now() - begin < std::chrono::seconds{2});
        TUTORIAL_CHECK(!search.snapshot().running);
    }

    // Destroying a running search must not hang.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().checked > 20; }));
    }

    // It can be started again, from the beginning.
    {
        primes::PrimeSearch search;
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 5; }));
        search.stop();
        search.start();
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().running; }));
        TUTORIAL_CHECK(waitFor([&] { return search.snapshot().primeCount >= 3; }));
    }

    return tutorial::testResult();
}

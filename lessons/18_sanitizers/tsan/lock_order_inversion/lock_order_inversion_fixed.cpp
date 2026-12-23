// Lock order inversion (fixed)
//
// std::scoped_lock takes several mutexes at once with a deadlock-free
// algorithm, so the order in which they are named does not matter.

#include <mutex>
#include <print>
#include <thread>

int main()
{
    std::mutex a;
    std::mutex b;

    std::thread first{[&] {
        std::scoped_lock lock{a, b};
        std::println("first: A and B");
    }};
    first.join();

    std::thread second{[&] {
        std::scoped_lock lock{b, a};
        std::println("second: B and A");
    }};
    second.join();
    return 0;
}

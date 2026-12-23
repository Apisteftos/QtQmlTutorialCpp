// Lock order inversion (broken)
//
// One thread locks A and then B. The other locks B and then A. If they run at
// the same time they can wait for each other forever (a deadlock).
// To keep this program from hanging, the threads run one after the other.
// ThreadSanitizer still sees the two orders and reports the danger.

#include <mutex>
#include <print>
#include <thread>

int main()
{
    std::mutex a;
    std::mutex b;

    std::thread first{[&] {
        std::lock_guard lockA{a};
        std::lock_guard lockB{b};
        std::println("first: A then B");
    }};
    first.join();

    std::thread second{[&] {
        std::lock_guard lockB{b};  // bug: the other order
        std::lock_guard lockA{a};
        std::println("second: B then A");
    }};
    second.join();
    return 0;
}

// Data race (fixed)
//
// std::atomic makes every increment one indivisible step. A std::mutex with a
// std::scoped_lock would work too, and is the choice when several values
// must change together.

#include <atomic>
#include <print>
#include <thread>

int main()
{
    std::atomic<int> counter{0};

    {
        std::jthread first{[&counter] {
            for (int i = 0; i < 100000; ++i) {
                ++counter;
            }
        }};
        std::jthread second{[&counter] {
            for (int i = 0; i < 100000; ++i) {
                ++counter;
            }
        }};
    }

    std::println("counter: {} (expected 200000)", counter.load());
    return 0;
}

// Data race (broken)
//
// Two threads change the same int without any protection. The result is
// wrong and the behavior is undefined.

#include <print>
#include <thread>

int main()
{
    int counter = 0;

    {
        std::jthread first{[&counter] {
            for (int i = 0; i < 100000; ++i) {
                ++counter;  // bug: unprotected access from two threads
            }
        }};
        std::jthread second{[&counter] {
            for (int i = 0; i < 100000; ++i) {
                ++counter;
            }
        }};
    }  // both threads are joined here

    std::println("counter: {} (expected 200000)", counter);
    return 0;
}

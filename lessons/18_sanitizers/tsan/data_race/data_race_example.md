# Data race

Tool: ThreadSanitizer. Run with the `tsan` preset.

## Command

```bash
cmake --preset tsan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset tsan --target demo_data_race_broken demo_data_race_fixed
./build/tsan/sanitizer_demos/demo_data_race_broken   # the report
./build/tsan/sanitizer_demos/demo_data_race_fixed    # no report
```

## The bug

Both threads read and write `counter` at the same time, with no lock and no atomic. In C++ this is undefined behavior. In practice the result is often below 200000, because two threads read the same old value and both write old + 1. It can also be right by luck, which makes this bug hard to find without a tool.

## The report (shortened)

```text
WARNING: ThreadSanitizer: data race
  Read of size 4 at 0x… by thread T2:
    #0 operator() data_race_broken.cpp:21

  Previous write of size 4 at 0x… by thread T1:
    #0 operator() data_race_broken.cpp:16

  Location is stack of main thread.

  Thread T2 (running) created by main thread at:
    #0 main data_race_broken.cpp:23

  Thread T1 (running) created by main thread at:
    #0 main data_race_broken.cpp:18

SUMMARY: ThreadSanitizer: data race data_race_broken.cpp:21 in operator()
```

## How to read it

`WARNING: ThreadSanitizer: data race` lists the two accesses: `Write of size 4 at ... by thread T2` and a `Previous write ... by thread T1`, each with a stack, then where the threads were created. Both stacks point to the line `++counter`. TSan finds a race even if the result of this run was correct.

## The fix

Make the variable `std::atomic<int>`, or protect all access with one `std::mutex` and `std::scoped_lock`. Use an atomic for one independent value, and a mutex when several values must change together.

## Source

#### `data_race_broken.cpp`

```cpp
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
```

#### `data_race_fixed.cpp`

```cpp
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
```

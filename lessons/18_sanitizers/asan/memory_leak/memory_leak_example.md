# Memory leak

Tool: LeakSanitizer (part of AddressSanitizer). Run with the `asan` preset.

## Command

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset asan --target demo_memory_leak_broken demo_memory_leak_fixed
./build/asan/sanitizer_demos/demo_memory_leak_broken   # the report
./build/asan/sanitizer_demos/demo_memory_leak_fixed    # no report
```

## The bug

Each `new std::string` is never deleted and the pointer is overwritten in the next step, so nobody can free the memory any more. A leak does not crash the program. A server that leaks a little for every request runs out of memory after days.

## The report (shortened)

```text
ERROR: LeakSanitizer: detected memory leaks

Direct leak of 96 byte(s) in 3 object(s) allocated from:
    #0 main memory_leak_broken.cpp:12

SUMMARY: AddressSanitizer: 96 byte(s) leaked in 3 allocation(s).
```

## How to read it

LeakSanitizer reports when the program ends: `detected memory leaks`, then one `Direct leak` per allocation site with the number of bytes and the stack of the `new`. `SUMMARY` gives the total. A leak that is still reachable from a global at the exit is not reported.

## The fix

Let an object own its memory: a value, `std::vector`, `std::string` or `std::unique_ptr`. In Qt, give every `QObject` a parent (it deletes its children).

## Source

#### `memory_leak_broken.cpp`

```cpp
// Memory leak (broken)
//
// Every object is allocated with new and never deleted. AddressSanitizer
// includes LeakSanitizer, which reports this when the program ends.

#include <print>
#include <string>

int main()
{
    for (int i = 0; i < 3; ++i) {
        auto* message = new std::string{"message " + std::to_string(i)};
        std::println("{}", *message);
    }  // bug: the pointer is lost, the string is never deleted
    return 0;
}
```

#### `memory_leak_fixed.cpp`

```cpp
// Memory leak (fixed)
//
// The strings are values. Their memory is released at the end of every loop step.

#include <print>
#include <string>

int main()
{
    for (int i = 0; i < 3; ++i) {
        const std::string message = "message " + std::to_string(i);
        std::println("{}", message);
    }
    return 0;
}
```

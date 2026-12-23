# Heap buffer overflow

Tool: AddressSanitizer. Run with the `asan` preset.

## Command

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset asan --target demo_heap_buffer_overflow_broken demo_heap_buffer_overflow_fixed
./build/asan/sanitizer_demos/demo_heap_buffer_overflow_broken   # the report
./build/asan/sanitizer_demos/demo_heap_buffer_overflow_fixed    # no report
```

## The bug

The loop uses `<=`, so the last step writes `values[4]` in an array of four `int`. The write lands behind the memory that `new` gave us. Without a tool, the program often seems to work, and then breaks somewhere else, much later.

## The report (shortened)

```text
ERROR: AddressSanitizer: heap-buffer-overflow on address 0x… at pc 0x… bp 0x… sp 0x…
WRITE of size 4 at 0x… thread T0
    #0 main heap_buffer_overflow_broken.cpp:14

0x… is located 0 bytes after 16-byte region [0x…,0x…)
allocated by thread T0 here:
    #0 main heap_buffer_overflow_broken.cpp:11

SUMMARY: AddressSanitizer: heap-buffer-overflow heap_buffer_overflow_broken.cpp:14 in main
```

## How to read it

The report starts with the kind of error (`heap-buffer-overflow`), the operation (`WRITE of size 4`), and the stack where it happened. Read the first frame that is in *your* file: it is the line of the bad write. The second block says where the memory came from (`allocated by thread T0 here`): it shows how big the block is, and that the address is `0 bytes after 16-byte region`, which means: directly behind the end.

## The fix

Use a `std::vector` and loop with the container's own size, or a range-for. The container owns the memory and `.at()` checks the index. Raw `new[]` with a hand-written loop is the root of the problem.

## Source

#### `heap_buffer_overflow_broken.cpp`

```cpp
// Heap buffer overflow (broken)
//
// The loop runs one step too far and writes behind the end of an array on the heap.

#include <cstddef>
#include <print>

int main()
{
    constexpr std::size_t size = 4;
    int* values = new int[size];

    for (std::size_t i = 0; i <= size; ++i) {  // bug: <= writes values[4]
        values[i] = static_cast<int>(i * i);
    }

    std::println("last value: {}", values[size - 1]);
    delete[] values;
    return 0;
}
```

#### `heap_buffer_overflow_fixed.cpp`

```cpp
// Heap buffer overflow (fixed)
//
// A std::vector owns its memory, and the range-for loop cannot leave the bounds.

#include <cstddef>
#include <print>
#include <vector>

int main()
{
    constexpr std::size_t size = 4;
    std::vector<int> values(size);

    for (std::size_t i = 0; i < values.size(); ++i) {
        values[i] = static_cast<int>(i * i);
    }

    std::println("last value: {}", values.back());
    return 0;
}
```

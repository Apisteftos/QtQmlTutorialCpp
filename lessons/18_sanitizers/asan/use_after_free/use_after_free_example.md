# Use after free

Tool: AddressSanitizer. Run with the `asan` preset.

## Command

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset asan --target demo_use_after_free_broken demo_use_after_free_fixed
./build/asan/sanitizer_demos/demo_use_after_free_broken   # the report
./build/asan/sanitizer_demos/demo_use_after_free_fixed    # no report
```

## The bug

A `std::vector` that grows may move all its elements to a bigger block and free the old one. `first` still holds the old address, so `*first` reads freed memory. This is called *iterator invalidation*, and it is one of the most common C++ bugs.

## The report (shortened)

```text
ERROR: AddressSanitizer: heap-use-after-free on address 0x… at pc 0x… bp 0x… sp 0x…
READ of size 4 at 0x… thread T0
    #0 main use_after_free_broken.cpp:16

0x… is located 0 bytes inside of 12-byte region [0x…,0x…)
freed by thread T0 here:
    #0 main use_after_free_broken.cpp:14

previously allocated by thread T0 here:
    #0 main use_after_free_broken.cpp:11

SUMMARY: AddressSanitizer: heap-use-after-free use_after_free_broken.cpp:16 in main
```

## How to read it

`heap-use-after-free` and `READ of size 4`. AddressSanitizer prints three stacks: where the bad read is, where the memory was freed (`freed by thread T0 here`, inside the vector's `push_back`) and where it was allocated. The middle one is the clue: something freed it, and that was your `push_back`.

## The fix

Do not keep pointers, references or iterators into a vector across a call that may add elements. Keep an index, and look the element up when you need it.

## Source

#### `use_after_free_broken.cpp`

```cpp
// Use after free (broken)
//
// push_back may move the elements of a vector to new memory. The pointer that
// was taken before still points to the old memory, which is freed.

#include <print>
#include <vector>

int main()
{
    std::vector<int> numbers{1, 2, 3};
    const int* first = &numbers[0];

    numbers.push_back(4);  // the vector grows: the old memory is released

    std::println("first: {}", *first);  // bug: reads freed memory
    return 0;
}
```

#### `use_after_free_fixed.cpp`

```cpp
// Use after free (fixed)
//
// An index stays valid when the vector grows. A pointer or an iterator does not.

#include <cstddef>
#include <print>
#include <vector>

int main()
{
    std::vector<int> numbers{1, 2, 3};
    const std::size_t first = 0;

    numbers.push_back(4);

    std::println("first: {}", numbers[first]);
    return 0;
}
```

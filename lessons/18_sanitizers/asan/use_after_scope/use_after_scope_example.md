# Use after scope

Tool: AddressSanitizer. Run with the `asan` preset.

## Command

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset asan --target demo_use_after_scope_broken demo_use_after_scope_fixed
./build/asan/sanitizer_demos/demo_use_after_scope_broken   # the report
./build/asan/sanitizer_demos/demo_use_after_scope_fixed    # no report
```

## The bug

A local variable exists only until the end of its block. The pointer is used after the closing brace, so it points to stack memory that the compiler may reuse for something else.

## The report (shortened)

```text
ERROR: AddressSanitizer: stack-use-after-scope on address 0x… at pc 0x… bp 0x… sp 0x…
READ of size 4 at 0x… thread T0
    #0 main use_after_scope_broken.cpp:16

Address 0x… is located in stack of thread T0 at offset 48 in frame
    #0 main use_after_scope_broken.cpp:9

  This frame has 2 object(s):
    [48, 52) 'value' (line 12) <== Memory access at offset 48 is inside this variable
    [64, 80) '<unknown>'
SUMMARY: AddressSanitizer: stack-use-after-scope use_after_scope_broken.cpp:16 in main
```

## How to read it

`stack-use-after-scope` says the memory is on the stack and its scope has ended. The report shows the variable (`'value' (line N) <== Memory access at offset ... is inside this variable`) and its line. GCC enables this check together with `-fsanitize=address`.

## The fix

Declare the variable in the scope that uses it, or return a value instead of a pointer. Never store the address of a local variable in something that lives longer.

## Source

#### `use_after_scope_broken.cpp`

```cpp
// Use after scope (broken)
//
// The pointer outlives the variable it points to. The variable lives on the
// stack and only until the closing brace.

#include <print>

int main()
{
    int* pointer = nullptr;
    {
        int value = 42;
        pointer = &value;
    }  // value ends here

    std::println("value: {}", *pointer);  // bug: reads a variable that is gone
    return 0;
}
```

#### `use_after_scope_fixed.cpp`

```cpp
// Use after scope (fixed)
//
// The variable is declared in the scope that also uses it.

#include <print>

int main()
{
    int value = 42;
    int* pointer = &value;

    std::println("value: {}", *pointer);
    return 0;
}
```

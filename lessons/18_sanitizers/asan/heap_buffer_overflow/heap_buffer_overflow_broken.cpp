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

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

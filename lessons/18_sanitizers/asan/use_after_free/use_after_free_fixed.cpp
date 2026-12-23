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

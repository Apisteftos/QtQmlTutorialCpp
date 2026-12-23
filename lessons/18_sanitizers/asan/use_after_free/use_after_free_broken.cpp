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

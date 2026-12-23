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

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

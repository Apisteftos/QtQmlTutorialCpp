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

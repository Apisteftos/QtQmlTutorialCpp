// Memory leak (broken)
//
// Every object is allocated with new and never deleted. AddressSanitizer
// includes LeakSanitizer, which reports this when the program ends.

#include <print>
#include <string>

int main()
{
    for (int i = 0; i < 3; ++i) {
        auto* message = new std::string{"message " + std::to_string(i)};
        std::println("{}", *message);
    }  // bug: the pointer is lost, the string is never deleted
    return 0;
}

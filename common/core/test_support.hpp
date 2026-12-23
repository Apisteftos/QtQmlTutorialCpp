#pragma once

// A tiny check macro for the Qt-free tests. A failed check prints the
// expression and the line, and makes the program exit with 1.

#include <print>

namespace tutorial {

inline int& failedChecks()
{
    static int count = 0;
    return count;
}

inline int testResult()
{
    return failedChecks() == 0 ? 0 : 1;
}

}  // namespace tutorial

#define TUTORIAL_CHECK(expression)                                               \
    do {                                                                         \
        if (!(expression)) {                                                     \
            std::println(stderr, "check failed in line {}: {}", __LINE__, #expression); \
            ++tutorial::failedChecks();                                          \
        }                                                                        \
    } while (false)

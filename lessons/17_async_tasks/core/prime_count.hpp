#pragma once

// Counting primes in a range. Plain C++23, no Qt. The functions only read their
// arguments and have no shared state, so any number of threads can call them at
// the same time.

#include <cstdint>
#include <future>
#include <vector>

namespace primecount {

struct Range {
    std::uint64_t begin = 0;  // included
    std::uint64_t end = 0;    // not included
};

// Cuts [0, limit) into pieces of at most chunkSize numbers.
std::vector<Range> splitRange(std::uint64_t limit, std::uint64_t chunkSize);

std::uint64_t countPrimes(Range range);

// The same work with std::async. The future gives the result with get(). It
// can not report progress and it can not be canceled.
std::future<std::uint64_t> countPrimesAsync(Range range);

}  // namespace primecount

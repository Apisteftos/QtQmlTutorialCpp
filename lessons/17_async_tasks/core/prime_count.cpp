#include "core/prime_count.hpp"

#include <algorithm>

namespace primecount {

namespace {
bool isPrime(std::uint64_t n)
{
    if (n < 2) {
        return false;
    }
    if (n % 2 == 0) {
        return n == 2;
    }
    for (std::uint64_t divisor = 3; divisor * divisor <= n; divisor += 2) {
        if (n % divisor == 0) {
            return false;
        }
    }
    return true;
}
}  // namespace

std::vector<Range> splitRange(std::uint64_t limit, std::uint64_t chunkSize)
{
    std::vector<Range> result;
    if (chunkSize == 0) {
        return result;
    }
    for (std::uint64_t begin = 0; begin < limit; begin += chunkSize) {
        result.push_back({begin, std::min(begin + chunkSize, limit)});
    }
    return result;
}

std::uint64_t countPrimes(Range range)
{
    std::uint64_t count = 0;
    for (std::uint64_t n = range.begin; n < range.end; ++n) {
        count += isPrime(n) ? 1 : 0;
    }
    return count;
}

std::future<std::uint64_t> countPrimesAsync(Range range)
{
    // launch::async starts a thread at once. Without it, the system may run
    // the function later, only when get() is called.
    return std::async(std::launch::async, [range] { return countPrimes(range); });
}

}  // namespace primecount

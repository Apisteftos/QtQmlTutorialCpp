// Prime count test
//
// Checks the pure functions and the std::async version.

#include "common/core/test_support.hpp"
#include "core/prime_count.hpp"

#include <future>
#include <numeric>

int main()
{
    // Known values: there are 25 primes below 100 and 1229 below 10000.
    TUTORIAL_CHECK(primecount::countPrimes({0, 100}) == 25);
    TUTORIAL_CHECK(primecount::countPrimes({0, 10000}) == 1229);
    TUTORIAL_CHECK(primecount::countPrimes({50, 50}) == 0);

    // The chunks cover the range without a gap and without overlap.
    const auto chunks = primecount::splitRange(10001, 3000);
    TUTORIAL_CHECK(chunks.size() == 4);
    TUTORIAL_CHECK(chunks.front().begin == 0);
    TUTORIAL_CHECK(chunks.back().end == 10001);
    for (std::size_t i = 1; i < chunks.size(); ++i) {
        TUTORIAL_CHECK(chunks[i].begin == chunks[i - 1].end);
    }
    TUTORIAL_CHECK(primecount::splitRange(10, 0).empty());
    TUTORIAL_CHECK(primecount::splitRange(0, 10).empty());

    // The sum of the chunks equals the whole.
    const std::uint64_t sum = std::accumulate(chunks.begin(), chunks.end(), std::uint64_t{0},
                                              [](std::uint64_t total, primecount::Range range) {
                                                  return total + primecount::countPrimes(range);
                                              });
    TUTORIAL_CHECK(sum == primecount::countPrimes({0, 10001}));

    // The same chunks with std::async, one future per chunk.
    std::vector<std::future<std::uint64_t>> futures;
    for (const primecount::Range range : chunks) {
        futures.push_back(primecount::countPrimesAsync(range));
    }
    std::uint64_t asyncSum = 0;
    for (auto& future : futures) {
        asyncSum += future.get();
    }
    TUTORIAL_CHECK(asyncSum == sum);

    return tutorial::testResult();
}

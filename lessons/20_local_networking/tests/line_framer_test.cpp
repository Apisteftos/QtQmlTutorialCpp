// LineFramer test
//
// A stream of bytes arrives in pieces. The framer must give back whole lines.

#include "common/core/test_support.hpp"
#include "core/line_framer.hpp"

#include <string>
#include <vector>

namespace {

std::vector<std::string> allLines(wire::LineFramer& framer)
{
    std::vector<std::string> lines;
    while (auto line = framer.next()) {
        lines.push_back(*line);
    }
    return lines;
}

}  // namespace

int main()
{
    // One line in one piece.
    {
        wire::LineFramer framer;
        framer.append("hello\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"hello"});
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    // A line that arrives in three pieces is given back only when it is complete.
    {
        wire::LineFramer framer;
        framer.append("he");
        TUTORIAL_CHECK(!framer.next().has_value());
        framer.append("llo wor");
        TUTORIAL_CHECK(!framer.next().has_value());
        framer.append("ld\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"hello world"});
    }

    // Several lines in one piece, and a start of the next one.
    {
        wire::LineFramer framer;
        framer.append("one\ntwo\r\n\nthr");
        TUTORIAL_CHECK((allLines(framer) == std::vector<std::string>{"one", "two", ""}));
        framer.append("ee\n");
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"three"});
    }

    // A line may be exactly as long as the limit, but not longer.
    {
        wire::LineFramer framer{5};
        framer.append("12345\n");
        TUTORIAL_CHECK(!framer.overflowed());
        TUTORIAL_CHECK(allLines(framer) == std::vector<std::string>{"12345"});
        framer.append("123456\n");
        TUTORIAL_CHECK(framer.overflowed());
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    // Bytes without a newline are an error too, as soon as they are too many.
    {
        wire::LineFramer framer{4};
        framer.append("abc");
        TUTORIAL_CHECK(!framer.overflowed());
        framer.append("de");
        TUTORIAL_CHECK(framer.overflowed());
        framer.append("more\n");
        TUTORIAL_CHECK(!framer.next().has_value());
    }

    return tutorial::testResult();
}

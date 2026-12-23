#pragma once

// Cuts a stream of bytes into lines. Plain C++23, no Qt.
//
// TCP is a stream, not a list of messages. One read can hold half a line, one
// line, or five lines. This class collects the bytes and hands out whole lines.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace wire {

class LineFramer {
public:
    // A line longer than `maxLineLength` bytes is an error, so a peer that never
    // sends a newline cannot make the buffer grow without a limit.
    explicit LineFramer(std::size_t maxLineLength = 1024);

    void append(std::string_view bytes);

    // The next complete line without its "\n" or "\r\n", or nothing if there is none.
    std::optional<std::string> next();

    // True after a line was too long. The buffer is empty then, and the owner
    // should close the connection.
    bool overflowed() const { return m_overflowed; }

private:
    std::string m_buffer;
    std::size_t m_maxLineLength;
    bool m_overflowed = false;
};

}  // namespace wire

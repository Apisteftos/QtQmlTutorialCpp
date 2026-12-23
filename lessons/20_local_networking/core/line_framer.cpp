#include "core/line_framer.hpp"

namespace wire {

LineFramer::LineFramer(std::size_t maxLineLength)
    : m_maxLineLength{maxLineLength}
{
}

void LineFramer::append(std::string_view bytes)
{
    if (m_overflowed) {
        return;
    }
    m_buffer.append(bytes);

    // Every piece between two newlines, and the unfinished piece at the end, must fit.
    std::size_t start = 0;
    while (true) {
        const std::size_t end = m_buffer.find('\n', start);
        const std::size_t length = (end == std::string::npos ? m_buffer.size() : end) - start;
        if (length > m_maxLineLength) {
            m_overflowed = true;
            m_buffer.clear();
            return;
        }
        if (end == std::string::npos) {
            return;
        }
        start = end + 1;
    }
}

std::optional<std::string> LineFramer::next()
{
    const std::size_t end = m_buffer.find('\n');
    if (end == std::string::npos) {
        return std::nullopt;
    }
    std::string line = m_buffer.substr(0, end);
    m_buffer.erase(0, end + 1);
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

}  // namespace wire

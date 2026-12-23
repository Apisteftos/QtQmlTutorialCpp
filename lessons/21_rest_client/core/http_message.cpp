#include "core/http_message.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <utility>

namespace http {

namespace {

std::string_view trim(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) {
        text.remove_prefix(1);
    }
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) {
        text.remove_suffix(1);
    }
    return text;
}

std::string lower(std::string_view text)
{
    std::string result{text};
    std::ranges::transform(result, result.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

}  // namespace

RequestParser::RequestParser(std::size_t maxHeaderBytes, std::size_t maxBodyBytes)
    : m_maxHeaderBytes{maxHeaderBytes}
    , m_maxBodyBytes{maxBodyBytes}
{
}

void RequestParser::fail(std::string message)
{
    m_state = State::Error;
    m_error = std::move(message);
    m_buffer.clear();
}

RequestParser::State RequestParser::feed(std::string_view bytes)
{
    if (m_state != State::NeedMore) {
        return m_state;
    }
    m_buffer.append(bytes);

    if (!m_headDone) {
        const std::size_t end = m_buffer.find("\r\n\r\n");
        if (end == std::string::npos || end > m_maxHeaderBytes) {
            if (m_buffer.size() > m_maxHeaderBytes) {
                fail("The headers are too large");
            }
            return m_state;
        }
        if (!parseHead(std::string_view{m_buffer}.substr(0, end))) {
            return m_state;
        }
        m_headDone = true;
        m_bodyStart = end + 4;
    }

    if (m_buffer.size() - m_bodyStart >= m_bodyLength) {
        m_request.body = m_buffer.substr(m_bodyStart, m_bodyLength);
        m_state = State::Complete;
    }
    return m_state;
}

bool RequestParser::parseHead(std::string_view head)
{
    // The request line: METHOD SP TARGET SP VERSION
    const std::size_t lineEnd = head.find("\r\n");
    const std::string_view line = head.substr(0, lineEnd);
    const std::size_t firstSpace = line.find(' ');
    const std::size_t secondSpace = firstSpace == std::string_view::npos ? firstSpace : line.find(' ', firstSpace + 1);
    if (secondSpace == std::string_view::npos) {
        fail("The request line is not valid");
        return false;
    }
    m_request.method = std::string{line.substr(0, firstSpace)};
    m_request.target = std::string{line.substr(firstSpace + 1, secondSpace - firstSpace - 1)};
    const std::string_view version = line.substr(secondSpace + 1);

    const bool methodOk = !m_request.method.empty()
        && std::ranges::all_of(m_request.method, [](unsigned char c) { return std::isupper(c) != 0; });
    if (!methodOk || m_request.target.empty() || m_request.target.front() != '/'
        || (version != "HTTP/1.1" && version != "HTTP/1.0")) {
        fail("The request line is not valid");
        return false;
    }

    // The header lines: Name: value
    std::size_t position = lineEnd == std::string_view::npos ? head.size() : lineEnd + 2;
    while (position < head.size()) {
        std::size_t next = head.find("\r\n", position);
        if (next == std::string_view::npos) {
            next = head.size();
        }
        const std::string_view header = head.substr(position, next - position);
        const std::size_t colon = header.find(':');
        if (colon == std::string_view::npos || colon == 0) {
            fail("A header line is not valid");
            return false;
        }
        m_request.headers[lower(header.substr(0, colon))] = std::string{trim(header.substr(colon + 1))};
        position = next + 2;
    }

    if (m_request.headers.contains("transfer-encoding")) {
        fail("Chunked bodies are not supported");
        return false;
    }
    if (const auto found = m_request.headers.find("content-length"); found != m_request.headers.end()) {
        const std::string& text = found->second;
        std::size_t length = 0;
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), length);
        if (error != std::errc{} || end != text.data() + text.size()) {
            fail("The Content-Length is not a number");
            return false;
        }
        if (length > m_maxBodyBytes) {
            fail("The body is too large");
            return false;
        }
        m_bodyLength = length;
    }
    return true;
}

std::string_view reasonPhrase(int status)
{
    switch (status) {
    case 200: return "OK";
    case 201: return "Created";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 500: return "Internal Server Error";
    default: return "Unknown";
    }
}

std::string buildResponse(int status, std::string_view contentType, std::string_view body)
{
    std::string response = "HTTP/1.1 " + std::to_string(status) + ' ' + std::string{reasonPhrase(status)} + "\r\n";
    response += "Content-Type: " + std::string{contentType} + "\r\n";
    response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
    response += "Connection: close\r\n\r\n";
    response += body;
    return response;
}

}  // namespace http

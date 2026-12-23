#pragma once

// A very small HTTP/1.1 request reader and response writer. Plain C++23, no Qt.
//
// It is only good enough for the stub server of this lesson: it reads the
// request line, the headers and a body with a Content-Length. It refuses
// everything else (for example chunked bodies) and limits every size.

#include <cstddef>
#include <map>
#include <string>
#include <string_view>

namespace http {

struct Request {
    std::string method;                         // "GET", "POST", ...
    std::string target;                         // "/books?x=1"
    std::map<std::string, std::string> headers; // names in lower case
    std::string body;
};

class RequestParser {
public:
    enum class State { NeedMore, Complete, Error };

    explicit RequestParser(std::size_t maxHeaderBytes = 8192, std::size_t maxBodyBytes = 65536);

    // Adds bytes. Call it every time data arrives, with pieces of any size.
    State feed(std::string_view bytes);

    State state() const { return m_state; }
    const Request& request() const { return m_request; }
    const std::string& error() const { return m_error; }

private:
    bool parseHead(std::string_view head);
    void fail(std::string message);

    std::string m_buffer;
    Request m_request;
    State m_state = State::NeedMore;
    std::string m_error;
    std::size_t m_maxHeaderBytes;
    std::size_t m_maxBodyBytes;
    std::size_t m_bodyStart = 0;
    std::size_t m_bodyLength = 0;
    bool m_headDone = false;
};

std::string_view reasonPhrase(int status);

// A complete response with Content-Length and "Connection: close".
std::string buildResponse(int status, std::string_view contentType, std::string_view body);

}  // namespace http

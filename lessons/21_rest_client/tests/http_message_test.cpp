// RequestParser and buildResponse test
//
// The request arrives in pieces, as it does from a socket.

#include "common/core/test_support.hpp"
#include "core/http_message.hpp"

#include <string>
#include <string_view>

namespace {

using State = http::RequestParser::State;

// Feeds the text one byte at a time, the hardest case for a parser.
State feedByByte(http::RequestParser& parser, std::string_view text)
{
    State state = State::NeedMore;
    for (const char c : text) {
        state = parser.feed(std::string_view{&c, 1});
    }
    return state;
}

}  // namespace

int main()
{
    // A simple GET with headers. Names are lower case, values are trimmed.
    {
        http::RequestParser parser;
        const auto state = parser.feed("GET /books?x=1 HTTP/1.1\r\nHost: 127.0.0.1\r\nAccept:  application/json \r\n\r\n");
        TUTORIAL_CHECK(state == State::Complete);
        TUTORIAL_CHECK(parser.request().method == "GET");
        TUTORIAL_CHECK(parser.request().target == "/books?x=1");
        TUTORIAL_CHECK(parser.request().headers.at("accept") == "application/json");
        TUTORIAL_CHECK(parser.request().body.empty());
    }

    // A POST with a body, in one piece and byte by byte.
    {
        const std::string text = "POST /books HTTP/1.1\r\nContent-Length: 15\r\n\r\n{\"title\":\"abc\"}";
        http::RequestParser whole;
        TUTORIAL_CHECK(whole.feed(text) == State::Complete);
        TUTORIAL_CHECK(whole.request().body == "{\"title\":\"abc\"}");

        http::RequestParser pieces;
        TUTORIAL_CHECK(feedByByte(pieces, text) == State::Complete);
        TUTORIAL_CHECK(pieces.request().body == "{\"title\":\"abc\"}");
    }

    // Not complete yet: the head, or the body, is missing a part.
    {
        http::RequestParser parser;
        TUTORIAL_CHECK(parser.feed("GET / HTTP/1.1\r\nHost: x") == State::NeedMore);
        TUTORIAL_CHECK(parser.feed("\r\n\r\n") == State::Complete);

        http::RequestParser body;
        TUTORIAL_CHECK(body.feed("POST / HTTP/1.1\r\nContent-Length: 4\r\n\r\nab") == State::NeedMore);
        TUTORIAL_CHECK(body.feed("cd") == State::Complete);
        TUTORIAL_CHECK(body.request().body == "abcd");
    }

    // Everything that is not valid is an error with a text, and it stays an error.
    {
        const char* bad[] = {
            "garbage\r\n\r\n",
            "get / HTTP/1.1\r\n\r\n",               // the method must be upper case
            "GET books HTTP/1.1\r\n\r\n",           // the target starts with a slash
            "GET / HTTP/2.0\r\n\r\n",
            "GET / HTTP/1.1\r\nno colon here\r\n\r\n",
            "POST / HTTP/1.1\r\nContent-Length: abc\r\n\r\n",
            "POST / HTTP/1.1\r\nContent-Length: -1\r\n\r\n",
            "POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n",
        };
        for (const char* text : bad) {
            http::RequestParser parser;
            TUTORIAL_CHECK(parser.feed(text) == State::Error);
            TUTORIAL_CHECK(!parser.error().empty());
            TUTORIAL_CHECK(parser.feed("GET / HTTP/1.1\r\n\r\n") == State::Error);
        }
    }

    // The limits: a long head without the end, and a large body.
    {
        http::RequestParser head{64, 100};
        TUTORIAL_CHECK(head.feed("GET / HTTP/1.1\r\n") == State::NeedMore);
        TUTORIAL_CHECK(head.feed(std::string(100, 'a')) == State::Error);

        http::RequestParser body{64, 10};
        TUTORIAL_CHECK(body.feed("POST / HTTP/1.1\r\nContent-Length: 11\r\n\r\n") == State::Error);
        TUTORIAL_CHECK(body.error() == "The body is too large");

        http::RequestParser exact{64, 10};
        TUTORIAL_CHECK(exact.feed("POST / HTTP/1.1\r\nContent-Length: 10\r\n\r\n0123456789") == State::Complete);
    }

    // The response has the right length and the status text.
    {
        const std::string response = http::buildResponse(404, "application/json", "{}");
        TUTORIAL_CHECK(response.starts_with("HTTP/1.1 404 Not Found\r\n"));
        TUTORIAL_CHECK(response.find("Content-Length: 2\r\n") != std::string::npos);
        TUTORIAL_CHECK(response.find("Connection: close\r\n\r\n{}") != std::string::npos);
    }

    return tutorial::testResult();
}

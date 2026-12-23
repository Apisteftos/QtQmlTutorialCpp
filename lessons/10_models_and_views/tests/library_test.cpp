// Library test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/library.hpp"

int main()
{
    auto books = library::Library::withSampleBooks();
    TUTORIAL_CHECK(books.size() == 4);
    TUTORIAL_CHECK(books.at(0).title == "Dune");
    TUTORIAL_CHECK(books.totalPages() == 412 + 365 + 560 + 204);

    books.add({"Emma", "Jane Austen", 474, false});
    TUTORIAL_CHECK(books.size() == 5);

    TUTORIAL_CHECK(books.remove(0));
    TUTORIAL_CHECK(books.at(0).title == "Cosmos");
    TUTORIAL_CHECK(!books.remove(99));

    TUTORIAL_CHECK(books.setRead(0, true));
    TUTORIAL_CHECK(books.at(0).read);
    TUTORIAL_CHECK(!books.setRead(99, true));

    return tutorial::testResult();
}

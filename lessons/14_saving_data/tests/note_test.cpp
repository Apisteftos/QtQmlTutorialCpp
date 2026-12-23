// Note test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/note.hpp"

int main()
{
    TUTORIAL_CHECK(notes::isValid({1, "Title", "", 0}));
    TUTORIAL_CHECK(!notes::isValid({1, "", "text", 0}));
    TUTORIAL_CHECK(!notes::isValid({1, "  \t ", "text", 0}));

    std::vector<notes::Note> list{{1, "a", "", 100}, {2, "b", "", 300}, {3, "c", "", 200}, {4, "d", "", 300}};
    notes::sortNotes(list, true);
    TUTORIAL_CHECK(list[0].id == 4);  // same time as 2, higher id first
    TUTORIAL_CHECK(list[1].id == 2);
    TUTORIAL_CHECK(list[3].id == 1);

    notes::sortNotes(list, false);
    TUTORIAL_CHECK(list[0].id == 1);
    TUTORIAL_CHECK(list[3].id == 4);

    return tutorial::testResult();
}

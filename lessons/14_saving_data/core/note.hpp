#pragma once

// A note and the rules about notes, in plain C++23. No Qt.

#include <cstdint>
#include <string>
#include <vector>

namespace notes {

struct Note {
    std::int64_t id = 0;
    std::string title;
    std::string body;
    std::int64_t created = 0;  // seconds since 1970
};

// A note needs a title that is not only spaces.
bool isValid(const Note& note);

void sortNotes(std::vector<Note>& list, bool newestFirst);

}  // namespace notes

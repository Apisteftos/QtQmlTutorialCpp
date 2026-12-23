#include "core/note.hpp"

#include <algorithm>

namespace notes {

bool isValid(const Note& note)
{
    return std::ranges::any_of(note.title, [](char c) { return c != ' ' && c != '\t' && c != '\n'; });
}

void sortNotes(std::vector<Note>& list, bool newestFirst)
{
    // Equal times fall back to the id, so the order is always the same.
    std::ranges::sort(list, [newestFirst](const Note& a, const Note& b) {
        if (a.created != b.created) {
            return newestFirst ? a.created > b.created : a.created < b.created;
        }
        return newestFirst ? a.id > b.id : a.id < b.id;
    });
}

}  // namespace notes

#pragma once

// A collection of books in plain C++23. No Qt.

#include <cstddef>
#include <string>
#include <vector>

namespace library {

struct Book {
    std::string title;
    std::string author;
    int pages = 0;
    bool read = false;
};

class Library {
public:
    static Library withSampleBooks();

    std::size_t size() const;
    const Book& at(std::size_t index) const;

    void add(Book book);
    // Returns false when the index is out of range.
    bool remove(std::size_t index);
    bool setRead(std::size_t index, bool read);
    int totalPages() const;

private:
    std::vector<Book> m_books;
};

}  // namespace library

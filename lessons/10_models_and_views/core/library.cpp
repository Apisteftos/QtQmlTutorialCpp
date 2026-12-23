#include "core/library.hpp"

#include <numeric>
#include <utility>

namespace library {

Library Library::withSampleBooks()
{
    Library library;
    library.add({"Dune", "Frank Herbert", 412, true});
    library.add({"Cosmos", "Carl Sagan", 365, false});
    library.add({"The Histories", "Herodotus", 560, false});
    library.add({"Solaris", "Stanislaw Lem", 204, true});
    return library;
}

std::size_t Library::size() const
{
    return m_books.size();
}

const Book& Library::at(std::size_t index) const
{
    return m_books.at(index);
}

void Library::add(Book book)
{
    m_books.push_back(std::move(book));
}

bool Library::remove(std::size_t index)
{
    if (index >= m_books.size()) {
        return false;
    }
    m_books.erase(m_books.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool Library::setRead(std::size_t index, bool read)
{
    if (index >= m_books.size()) {
        return false;
    }
    m_books[index].read = read;
    return true;
}

int Library::totalPages() const
{
    return std::accumulate(m_books.begin(), m_books.end(), 0,
                           [](int sum, const Book& book) { return sum + book.pages; });
}

}  // namespace library

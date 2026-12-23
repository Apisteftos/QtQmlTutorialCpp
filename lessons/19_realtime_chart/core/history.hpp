#pragma once

// The last N values of a signal. When it is full, a new value replaces the
// oldest one. Plain C++23, no Qt. Not thread safe: one thread owns it.

#include <cstddef>
#include <vector>

namespace live {

class History {
public:
    explicit History(std::size_t capacity)
        : m_values(capacity == 0 ? 1 : capacity)
    {
    }

    void push(double value)
    {
        m_values[(m_head + m_size) % m_values.size()] = value;
        if (m_size < m_values.size()) {
            ++m_size;
        } else {
            m_head = (m_head + 1) % m_values.size();
        }
    }

    void clear()
    {
        m_head = 0;
        m_size = 0;
    }

    std::size_t size() const { return m_size; }
    std::size_t capacity() const { return m_values.size(); }

    // Index 0 is the oldest value.
    double at(std::size_t index) const { return m_values[(m_head + index) % m_values.size()]; }

private:
    std::vector<double> m_values;
    std::size_t m_head = 0;
    std::size_t m_size = 0;
};

}  // namespace live

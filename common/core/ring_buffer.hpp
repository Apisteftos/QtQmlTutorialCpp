#pragma once

// A bounded FIFO queue that is safe to use from several threads.
// push() never blocks. When the buffer is full, the oldest item is dropped
// and counted, so a slow reader can never stall a fast producer.

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>

namespace tutorial {

template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t capacity)
        : m_items(capacity == 0 ? 1 : capacity)
    {
    }

    void push(const T& value)
    {
        std::scoped_lock lock{m_mutex};
        if (m_size == m_items.size()) {
            m_head = (m_head + 1) % m_items.size();
            --m_size;
            ++m_dropped;
        }
        m_items[(m_head + m_size) % m_items.size()] = value;
        ++m_size;
    }

    std::optional<T> pop()
    {
        std::scoped_lock lock{m_mutex};
        if (m_size == 0) {
            return std::nullopt;
        }
        T value = m_items[m_head];
        m_head = (m_head + 1) % m_items.size();
        --m_size;
        return value;
    }

    // Moves every waiting item to the end of `out`, oldest first.
    std::size_t drain(std::vector<T>& out)
    {
        std::scoped_lock lock{m_mutex};
        const std::size_t count = m_size;
        for (std::size_t i = 0; i < count; ++i) {
            out.push_back(m_items[(m_head + i) % m_items.size()]);
        }
        m_head = 0;
        m_size = 0;
        return count;
    }

    std::size_t size() const
    {
        std::scoped_lock lock{m_mutex};
        return m_size;
    }

    std::size_t capacity() const { return m_items.size(); }

    std::uint64_t dropped() const
    {
        std::scoped_lock lock{m_mutex};
        return m_dropped;
    }

private:
    mutable std::mutex m_mutex;
    std::vector<T> m_items;
    std::size_t m_head = 0;
    std::size_t m_size = 0;
    std::uint64_t m_dropped = 0;
};

}  // namespace tutorial

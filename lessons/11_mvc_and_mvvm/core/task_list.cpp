#include "core/task_list.hpp"

#include <algorithm>

namespace tasks {

namespace {
std::string trimmed(std::string_view text)
{
    const auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\n'; };
    while (!text.empty() && isSpace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && isSpace(text.back())) {
        text.remove_suffix(1);
    }
    return std::string{text};
}
}  // namespace

TaskList TaskList::withSampleTasks()
{
    TaskList list;
    list.add("Write the lesson");
    list.add("Run the tests");
    list.toggle(1);
    return list;
}

std::size_t TaskList::size() const
{
    return m_tasks.size();
}

const Task& TaskList::at(std::size_t index) const
{
    return m_tasks.at(index);
}

bool TaskList::isValidTitle(std::string_view title)
{
    return !trimmed(title).empty();
}

bool TaskList::add(std::string_view title)
{
    if (!isValidTitle(title)) {
        return false;
    }
    m_tasks.push_back({trimmed(title), false});
    return true;
}

bool TaskList::remove(std::size_t index)
{
    if (index >= m_tasks.size()) {
        return false;
    }
    m_tasks.erase(m_tasks.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}

bool TaskList::toggle(std::size_t index)
{
    if (index >= m_tasks.size()) {
        return false;
    }
    m_tasks[index].done = !m_tasks[index].done;
    return true;
}

std::size_t TaskList::removeDone()
{
    return std::erase_if(m_tasks, [](const Task& task) { return task.done; });
}

std::size_t TaskList::openCount() const
{
    return static_cast<std::size_t>(
        std::count_if(m_tasks.begin(), m_tasks.end(), [](const Task& task) { return !task.done; }));
}

}  // namespace tasks

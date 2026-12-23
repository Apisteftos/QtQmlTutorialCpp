#pragma once

// The task list used by both the MVC and the MVVM version. Plain C++23, no Qt.
// All rules about tasks are here, so both versions behave the same.

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace tasks {

struct Task {
    std::string title;
    bool done = false;
};

class TaskList {
public:
    static TaskList withSampleTasks();

    std::size_t size() const;
    const Task& at(std::size_t index) const;

    // A title must contain something other than spaces.
    static bool isValidTitle(std::string_view title);
    // Returns false when the title is not valid.
    bool add(std::string_view title);
    bool remove(std::size_t index);
    bool toggle(std::size_t index);
    // Removes all finished tasks and returns how many were removed.
    std::size_t removeDone();
    std::size_t openCount() const;

private:
    std::vector<Task> m_tasks;
};

}  // namespace tasks

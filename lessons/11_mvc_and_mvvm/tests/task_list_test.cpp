// TaskList test
//
// The core code has no Qt, so this test is a plain C++ program.

#include "common/core/test_support.hpp"
#include "core/task_list.hpp"

int main()
{
    auto list = tasks::TaskList::withSampleTasks();
    TUTORIAL_CHECK(list.size() == 2);
    TUTORIAL_CHECK(list.openCount() == 1);

    TUTORIAL_CHECK(tasks::TaskList::isValidTitle("x"));
    TUTORIAL_CHECK(!tasks::TaskList::isValidTitle("  "));
    TUTORIAL_CHECK(!list.add(""));
    TUTORIAL_CHECK(!list.add("   \t "));
    TUTORIAL_CHECK(list.add("  Buy milk  "));
    TUTORIAL_CHECK(list.at(2).title == "Buy milk");
    TUTORIAL_CHECK(list.openCount() == 2);

    TUTORIAL_CHECK(list.toggle(0));
    TUTORIAL_CHECK(list.openCount() == 1);
    TUTORIAL_CHECK(!list.toggle(9));

    TUTORIAL_CHECK(list.removeDone() == 2);
    TUTORIAL_CHECK(list.size() == 1);
    TUTORIAL_CHECK(list.at(0).title == "Buy milk");

    TUTORIAL_CHECK(list.remove(0));
    TUTORIAL_CHECK(!list.remove(0));

    return tutorial::testResult();
}

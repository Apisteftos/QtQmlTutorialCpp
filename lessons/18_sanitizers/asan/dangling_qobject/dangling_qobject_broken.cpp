// Dangling QObject pointer (broken)
//
// A QObject deletes its children when it is deleted. The raw pointer to the
// child does not know that.

#include <QObject>

#include <print>

int main()
{
    auto* parent = new QObject;
    auto* child = new QObject{parent};
    child->setObjectName("child");

    delete parent;  // deletes the child too

    std::println("name: {}", child->objectName().toStdString());  // bug: the child is gone
    return 0;
}

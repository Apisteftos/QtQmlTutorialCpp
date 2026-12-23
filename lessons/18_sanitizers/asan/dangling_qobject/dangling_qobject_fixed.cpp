// Dangling QObject pointer (fixed)
//
// QPointer is a guarded pointer: it becomes null when the QObject is deleted.
// The other solution is ownership: do not keep a pointer to a child that you
// do not own, or keep the parent alive as long as the pointer is used.

#include <QObject>
#include <QPointer>

#include <print>

int main()
{
    auto* parent = new QObject;
    QPointer<QObject> child = new QObject{parent};
    child->setObjectName("child");

    delete parent;

    if (child) {
        std::println("name: {}", child->objectName().toStdString());
    } else {
        std::println("the child is gone");
    }
    return 0;
}

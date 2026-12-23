# Dangling QObject pointer

Tool: AddressSanitizer. Run with the `asan` preset.

## Command

```bash
cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset asan --target demo_dangling_qobject_broken demo_dangling_qobject_fixed
./build/asan/sanitizer_demos/demo_dangling_qobject_broken   # the report
./build/asan/sanitizer_demos/demo_dangling_qobject_fixed    # no report
```

## The bug

Deleting a `QObject` deletes its children. `child` is a plain pointer and cannot know. This is the usual way a `QObject` pointer dangles: an owner deletes the object while another part of the program still holds a pointer.

## The report (shortened)

```text
ERROR: AddressSanitizer: heap-use-after-free on address 0x… at pc 0x… bp 0x… sp 0x…
WRITE of size 4 at 0x… thread T0
    #0 bool QAtomicOps<int>::deref<int>(std::atomic<int>&)
    #1 QString::~QString()
    #2 main dangling_qobject_broken.cpp:18

0x… is located 0 bytes inside of 28-byte region [0x…,0x…)
freed by thread T0 here:
    #0 QObjectPrivate::~QObjectPrivate() qobject.cpp:209

previously allocated by thread T0 here:
    #0 allocateData qarraydata.cpp:139

SUMMARY: AddressSanitizer: heap-use-after-free in bool QAtomicOps<int>::deref<int>(std::atomic<int>&)
```

## How to read it

`heap-use-after-free` again, but the deleting stack goes through `QObject::~QObject` and `QObjectPrivate::deleteChildren`. That tells you that a parent took the child with it.

## The fix

Two solutions. *Ownership:* decide who owns the object and let everyone else ask the owner, or keep the owner alive longer than the users. *`QPointer`:* a guarded pointer that is set to null when the `QObject` is deleted. Check it before use. Use `QPointer` for observers that do not own the object. (`std::unique_ptr` is for objects without a parent. Never give a `QObject` both a parent and a `unique_ptr`.)

## Source

#### `dangling_qobject_broken.cpp`

```cpp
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
```

#### `dangling_qobject_fixed.cpp`

```cpp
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
```

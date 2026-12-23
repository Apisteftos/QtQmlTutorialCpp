# Lesson 11: MVC and MVVM

## Goal

Build one task list as MVC and as MVVM on a shared `core/`, and learn when to use which.

## Screenshot

![MVC and MVVM](../../docs/screenshots/11_mvc_and_mvvm.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_11_mvc_and_mvvm
./build/debug/bin/lesson_11_mvc_and_mvvm
```

## Explanation

Both versions manage a small task list. They share one `core/task_list.hpp`, which holds every rule (a title may not be
blank, what "open" means, what "clear done" removes). Only the way the screen is connected to the data differs.

### MVC

```mermaid
flowchart LR
    user([User]) -->|action| view["View (QML)"]
    view -->|"calls"| controller[Controller]
    controller -->|"changes"| model[Model]
    model -.->|"signals: rows changed"| view
    model --> core[(core::TaskList)]
```

- The **model** (`TaskModel`) owns the data and sends signals when it changes.
- The **view** (`MvcView.qml`) shows the model and forwards each user action to the controller.
- The **controller** (`TaskController`) turns an action into a change of the model. It does not touch the view.
- The view updates *because the model signals*, never because the controller tells it.
- Presentation logic stays in the view: it decides that "Add" is disabled for an empty text, and it clears the text field after adding.

### MVVM

```mermaid
flowchart LR
    user([User]) -->|action| view["View (QML)"]
    view <-->|"bindings: properties"| vm[ViewModel]
    view -->|"commands"| vm
    vm --> model[TaskModel]
    model --> core[(core::TaskList)]
```

- The **view** (`MvvmView.qml`) only binds to properties of the view model and calls its commands.
- The **view model** (`TaskViewModel`) exposes the data *and the state of the screen*: `newTitle`, `canAdd`, `summary`.
  It never refers to a QML item, so it is tested without QML (`tests/mvvm_test.cpp`).
- The view has no logic: delete the QML and the behavior is still fully testable.

### Comparison

| | MVC | MVVM |
| --- | --- | --- |
| View talks to | model (read) and controller (act) | one view model |
| Who updates the view | signals of the model | bindings to view model properties |
| Screen state (typed text, enabled buttons) | in the view | in the view model |
| Logic in QML | some | almost none |
| Testing without QML | model and controller | everything except the layout |
| Fits QML | works, but the view needs to wire two objects | natural: bindings are what QML is good at |

### When to use which

- Use **MVVM** for Qt Quick applications with state on the screen: forms, dialogs, settings, anything with enabled/disabled
  controls or computed texts. It is the style the other lessons of this repository use.
- Use **MVC** when the screen is a thin display of a model that several parts of the program change, and the actions are
  simple. It is also a good fit when you already have a model and want to add actions without growing the model.
- The two mix in practice. Do not argue about names. Keep the rules in `core`, keep Qt types out of it, keep the view free of rules.

### How this differs from Qt's model/view classes (lesson 10)

`QAbstractItemModel`, `ListView` and delegates are a *mechanism* for showing lists and tables. They solve one problem: how a
view shows many rows and updates only the rows that changed. MVC and MVVM are *architecture patterns* for a whole screen: who
holds the state and who is allowed to change what. The lessons combine them: `TaskModel` is a Qt model (lesson 10) and it is the
"model" of MVC, and the view model of MVVM hands the same Qt model to the `ListView` in its `tasks` property.

**Limits of this example.** `TaskModel::addTask` shows a rule for models: ask the core first, and call `beginInsertRows` only when a row will really be added. The tests check
both versions through the same steps (`exercise()` in `tst_mvc_mvvm.qml`), but the screen was only checked by eye in the
screenshot.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson11
    CORE_SOURCES core/task_list.cpp core/task_list.hpp
    BACKEND_SOURCES backend/task_model.cpp backend/task_model.hpp
                    backend/task_controller.cpp backend/task_controller.hpp
                    backend/task_view_model.cpp backend/task_view_model.hpp
    QML_FILES qml/Main.qml qml/MvcView.qml qml/MvvmView.qml
    CORE_TESTS tests/task_list_test.cpp
    BACKEND_TESTS tests/mvc_test.cpp tests/mvvm_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 11: MVC and MVVM
//
// Builds the same task list twice, once as MVC and once as MVVM, on one shared
// core. The tabs show the two versions.

#include "common/ui/app_support.hpp"

#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <print>

int main(int argc, char* argv[])
{
    QGuiApplication app{argc, argv};
    tutorial::useBasicStyle();

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] {
            std::println(stderr, "The QML file could not be loaded");
            QCoreApplication::exit(1);
        },
        Qt::QueuedConnection);
    engine.loadFromModule("Lesson11", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/task_controller.cpp`

```cpp
#include "backend/task_controller.hpp"

TaskController::TaskController(QObject* parent)
    : QObject{parent}
{
}

TaskModel* TaskController::model() const
{
    return m_model;
}

void TaskController::setModel(TaskModel* model)
{
    if (m_model == model) {
        return;
    }
    m_model = model;
    emit modelChanged();
}

void TaskController::addTask(const QString& title)
{
    if (m_model) {
        m_model->addTask(title);
    }
}

void TaskController::toggleTask(int row)
{
    if (m_model) {
        m_model->toggleTask(row);
    }
}

void TaskController::removeTask(int row)
{
    if (m_model) {
        m_model->removeTask(row);
    }
}

void TaskController::clearDone()
{
    if (m_model) {
        m_model->clearDone();
    }
}
```

#### `backend/task_controller.hpp`

```cpp
#pragma once

// The controller of the MVC version. The view sends every user action here.
// The controller changes the model. It does not update the view: the view
// listens to the signals of the model.

#include "backend/task_model.hpp"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class TaskController : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(TaskModel* model READ model WRITE setModel NOTIFY modelChanged)

public:
    explicit TaskController(QObject* parent = nullptr);

    TaskModel* model() const;
    void setModel(TaskModel* model);

    Q_INVOKABLE void addTask(const QString& title);
    Q_INVOKABLE void toggleTask(int row);
    Q_INVOKABLE void removeTask(int row);
    Q_INVOKABLE void clearDone();

signals:
    void modelChanged();

private:
    QPointer<TaskModel> m_model;
};
```

#### `backend/task_model.cpp`

```cpp
#include "backend/task_model.hpp"

TaskModel::TaskModel(QObject* parent)
    : QAbstractListModel{parent}
    , m_tasks{tasks::TaskList::withSampleTasks()}
{
}

int TaskModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_tasks.size());
}

QVariant TaskModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return {};
    }
    const tasks::Task& task = m_tasks.at(static_cast<std::size_t>(index.row()));
    switch (role) {
    case TitleRole:
    case Qt::DisplayRole:
        return QString::fromStdString(task.title);
    case DoneRole:
        return task.done;
    default:
        return {};
    }
}

QHash<int, QByteArray> TaskModel::roleNames() const
{
    return {{TitleRole, "title"}, {DoneRole, "done"}};
}

int TaskModel::count() const
{
    return rowCount();
}

int TaskModel::openCount() const
{
    return static_cast<int>(m_tasks.openCount());
}

bool TaskModel::addTask(const QString& title)
{
    const std::string text = title.toStdString();
    // Ask the core first. begin/endInsertRows must only surround a real change.
    if (!tasks::TaskList::isValidTitle(text)) {
        return false;
    }
    const int row = rowCount();
    beginInsertRows({}, row, row);
    m_tasks.add(text);
    endInsertRows();
    emit changed();
    return true;
}

bool TaskModel::toggleTask(int row)
{
    if (row < 0 || !m_tasks.toggle(static_cast<std::size_t>(row))) {
        return false;
    }
    emit dataChanged(index(row), index(row), {DoneRole});
    emit changed();
    return true;
}

bool TaskModel::removeTask(int row)
{
    if (row < 0 || row >= rowCount()) {
        return false;
    }
    beginRemoveRows({}, row, row);
    m_tasks.remove(static_cast<std::size_t>(row));
    endRemoveRows();
    emit changed();
    return true;
}

void TaskModel::clearDone()
{
    beginResetModel();
    const std::size_t removed = m_tasks.removeDone();
    endResetModel();
    if (removed > 0) {
        emit changed();
    }
}
```

#### `backend/task_model.hpp`

```cpp
#pragma once

// The model of both versions. It owns a tasks::TaskList and shows it as a
// list model. Its change methods are plain C++ methods, not Q_INVOKABLE, so
// QML cannot call them. Only a controller or a view model changes the model.

#include "core/task_list.hpp"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

class TaskModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int openCount READ openCount NOTIFY changed)

public:
    enum Role { TitleRole = Qt::UserRole + 1, DoneRole };

    explicit TaskModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    int openCount() const;

    bool addTask(const QString& title);
    bool toggleTask(int row);
    bool removeTask(int row);
    void clearDone();

signals:
    // Emitted after every change. Views update from this signal.
    void changed();

private:
    tasks::TaskList m_tasks;
};
```

#### `backend/task_view_model.cpp`

```cpp
#include "backend/task_view_model.hpp"

TaskViewModel::TaskViewModel(QObject* parent)
    : QObject{parent}
{
    connect(&m_model, &TaskModel::changed, this, &TaskViewModel::summaryChanged);
}

QAbstractItemModel* TaskViewModel::tasks()
{
    return &m_model;
}

QString TaskViewModel::newTitle() const
{
    return m_newTitle;
}

void TaskViewModel::setNewTitle(const QString& title)
{
    if (m_newTitle == title) {
        return;
    }
    m_newTitle = title;
    emit newTitleChanged();
}

bool TaskViewModel::canAdd() const
{
    return !m_newTitle.trimmed().isEmpty();
}

QString TaskViewModel::summary() const
{
    return tr("%1 of %2 tasks open").arg(m_model.openCount()).arg(m_model.count());
}

void TaskViewModel::add()
{
    if (canAdd() && m_model.addTask(m_newTitle)) {
        setNewTitle({});
    }
}

void TaskViewModel::toggle(int row)
{
    m_model.toggleTask(row);
}

void TaskViewModel::remove(int row)
{
    m_model.removeTask(row);
}

void TaskViewModel::clearDone()
{
    m_model.clearDone();
}
```

#### `backend/task_view_model.hpp`

```cpp
#pragma once

// The view model of the MVVM version. The view binds to its properties and
// calls its commands. It holds the state of the screen too: the text being
// typed, whether "Add" is allowed and the summary text. It never refers to a
// QML item.

#include "backend/task_model.hpp"

#include <QAbstractItemModel>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class TaskViewModel : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QAbstractItemModel* tasks READ tasks CONSTANT)
    Q_PROPERTY(QString newTitle READ newTitle WRITE setNewTitle NOTIFY newTitleChanged)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY newTitleChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)

public:
    explicit TaskViewModel(QObject* parent = nullptr);

    QAbstractItemModel* tasks();
    QString newTitle() const;
    void setNewTitle(const QString& title);
    bool canAdd() const;
    QString summary() const;

    // Commands
    Q_INVOKABLE void add();
    Q_INVOKABLE void toggle(int row);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void clearDone();

signals:
    void newTitleChanged();
    void summaryChanged();

private:
    TaskModel m_model;
    QString m_newTitle;
};
```

#### `core/task_list.cpp`

```cpp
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
```

#### `core/task_list.hpp`

```cpp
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
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 640
    height: 560
    visible: true
    title: qsTr("MVC and MVVM")
    color: Theme.background

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabs

            Layout.fillWidth: true

            TabButton { text: qsTr("MVC") }
            TabButton { text: qsTr("MVVM") }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabs.currentIndex

            MvcView {}
            MvvmView {}
        }
    }
}
```

#### `qml/MvcView.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

// MVC. The view reads from the model and sends every action to the controller.
// The view itself decides when "Add" is enabled and when the input is cleared.
Item {
    id: root

    TaskModel {
        id: model
    }

    TaskController {
        id: controller

        model: model
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Tasks (MVC)")

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            TextField {
                id: input

                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("New task")
                onAccepted: addButton.clicked()
            }

            AppButton {
                id: addButton

                objectName: "addButton"
                text: qsTr("Add")
                enabled: input.text.trim().length > 0
                onClicked: {
                    controller.addTask(input.text)
                    input.clear()
                }
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: model

            delegate: RowLayout {
                id: row

                required property int index
                required property string title
                required property bool done

                width: list.width

                CheckBox {
                    objectName: "doneBox"
                    text: row.title
                    checked: row.done
                    Layout.fillWidth: true
                    onToggled: controller.toggleTask(row.index)
                }

                AppButton {
                    objectName: "removeButton"
                    text: qsTr("Remove")
                    onClicked: controller.removeTask(row.index)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: qsTr("%1 of %2 tasks open").arg(model.openCount).arg(model.count)
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear done")
                onClicked: controller.clearDone()
            }
        }
    }
}
```

#### `qml/MvvmView.qml`

```qml
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

// MVVM. The view binds to properties of one view model and calls its
// commands. There is no logic here: "canAdd" and "summary" come from the view model.
Item {
    id: root

    TaskViewModel {
        id: viewModel
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Tasks (MVVM)")

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            TextField {
                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("New task")
                text: viewModel.newTitle
                onTextEdited: viewModel.newTitle = text
                onAccepted: viewModel.add()
            }

            AppButton {
                objectName: "addButton"
                text: qsTr("Add")
                enabled: viewModel.canAdd
                onClicked: viewModel.add()
            }
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: viewModel.tasks

            delegate: RowLayout {
                id: row

                required property int index
                required property string title
                required property bool done

                width: list.width

                CheckBox {
                    objectName: "doneBox"
                    text: row.title
                    checked: row.done
                    Layout.fillWidth: true
                    onToggled: viewModel.toggle(row.index)
                }

                AppButton {
                    objectName: "removeButton"
                    text: qsTr("Remove")
                    onClicked: viewModel.remove(row.index)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: viewModel.summary
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear done")
                onClicked: viewModel.clearDone()
            }
        }
    }
}
```

#### `tests/mvc_test.cpp`

```cpp
// MVC test
//
// The controller changes the model, and the model announces the change.

#include "backend/task_controller.hpp"
#include "backend/task_model.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class MvcTest : public QObject {
    Q_OBJECT

private slots:
    void modelPassesTheTester()
    {
        TaskModel model;
        QAbstractItemModelTester tester{&model};
        model.addTask(QStringLiteral("One more"));
        model.toggleTask(0);
        model.removeTask(1);
        model.clearDone();
    }

    void controllerChangesTheModel()
    {
        TaskModel model;
        TaskController controller;
        controller.setModel(&model);
        QSignalSpy changed{&model, &TaskModel::changed};

        controller.addTask(QStringLiteral("Third"));
        QCOMPARE(model.count(), 3);
        QCOMPARE(model.openCount(), 2);
        QCOMPARE(changed.count(), 1);

        controller.toggleTask(0);
        QCOMPARE(model.openCount(), 1);

        controller.removeTask(0);
        QCOMPARE(model.count(), 2);
    }

    void blankTitleIsRefused()
    {
        TaskModel model;
        QSignalSpy changed{&model, &TaskModel::changed};
        QVERIFY(!model.addTask(QStringLiteral("   ")));
        QCOMPARE(model.count(), 2);
        QCOMPARE(changed.count(), 0);
    }

    void controllerWithoutModelDoesNothing()
    {
        TaskController controller;
        controller.addTask(QStringLiteral("Nobody listens"));
        controller.clearDone();
    }

    void controllerSurvivesAModelThatIsGone()
    {
        TaskController controller;
        {
            TaskModel model;
            controller.setModel(&model);
        }
        QVERIFY(controller.model() == nullptr);
        controller.removeTask(0);
    }
};

QTEST_GUILESS_MAIN(MvcTest)
#include "mvc_test.moc"
```

#### `tests/mvvm_test.cpp`

```cpp
// MVVM test
//
// The view model is tested like any QObject: no QML is needed, because it
// never refers to QML items.

#include "backend/task_view_model.hpp"

#include <QSignalSpy>
#include <QTest>

class MvvmTest : public QObject {
    Q_OBJECT

private slots:
    void canAddFollowsTheText()
    {
        TaskViewModel viewModel;
        QVERIFY(!viewModel.canAdd());
        viewModel.setNewTitle(QStringLiteral("  "));
        QVERIFY(!viewModel.canAdd());
        viewModel.setNewTitle(QStringLiteral("Water the plants"));
        QVERIFY(viewModel.canAdd());
    }

    void addUsesAndClearsTheText()
    {
        TaskViewModel viewModel;
        QSignalSpy summary{&viewModel, &TaskViewModel::summaryChanged};
        viewModel.setNewTitle(QStringLiteral("Water the plants"));
        viewModel.add();
        QCOMPARE(viewModel.newTitle(), QString{});
        QCOMPARE(viewModel.tasks()->rowCount(), 3);
        QCOMPARE(viewModel.summary(), QStringLiteral("2 of 3 tasks open"));
        QCOMPARE(summary.count(), 1);
    }

    void addWithoutTextDoesNothing()
    {
        TaskViewModel viewModel;
        viewModel.add();
        QCOMPARE(viewModel.tasks()->rowCount(), 2);
    }

    void commands()
    {
        TaskViewModel viewModel;
        viewModel.toggle(0);
        QCOMPARE(viewModel.summary(), QStringLiteral("0 of 2 tasks open"));
        viewModel.clearDone();
        QCOMPARE(viewModel.tasks()->rowCount(), 0);
        viewModel.remove(0);
    }
};

QTEST_GUILESS_MAIN(MvvmTest)
#include "mvvm_test.moc"
```

#### `tests/task_list_test.cpp`

```cpp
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
```

#### `tests/tst_mvc_mvvm.qml`

```qml
import QtQuick
import QtTest
import Lesson11

TestCase {
    id: testCase

    name: "MvcAndMvvm"
    width: 640
    height: 480
    visible: true
    when: windowShown

    Component {
        id: mvcComponent

        MvcView {
            width: 640
            height: 480
        }
    }

    Component {
        id: mvvmComponent

        MvvmView {
            width: 640
            height: 480
        }
    }

    // Both views must behave the same. The same steps run on each of them.
    function exercise(view) {
        const list = findChild(view, "list")
        const input = findChild(view, "input")
        const add = findChild(view, "addButton")
        const summary = findChild(view, "summaryLabel")

        compare(list.count, 2)
        compare(summary.text, "1 of 2 tasks open")
        compare(add.enabled, false)

        input.forceActiveFocus()
        keyClick(Qt.Key_X)
        compare(add.enabled, true)
        add.clicked()
        compare(list.count, 3)
        compare(input.text, "")
        compare(add.enabled, false)
        compare(summary.text, "2 of 3 tasks open")

        tryVerify(function () { return findChild(list.contentItem, "doneBox") !== null })
        findChild(list.contentItem, "doneBox").toggled()
        // The first task is now done, like the second one. Clearing removes both.
        findChild(view, "clearButton").clicked()
        compare(list.count, 1)
    }

    function test_mvc_view() {
        exercise(createTemporaryObject(mvcComponent, testCase))
    }

    function test_mvvm_view() {
        exercise(createTemporaryObject(mvvmComponent, testCase))
    }
}
```

## Reference

- Headers: `<QAbstractListModel>`, `<QAbstractItemModelTester>`, `<QPointer>`, `<QtQml/qqmlregistration.h>`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Quick Controls, Qt Test
- C++ standard: C++23 (`std::erase_if`, `std::string_view`)

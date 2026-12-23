# Lesson 13: Plugins

## Goal

Load plugins from one interface at run time, so that an application can be extended without changing the host.

## Screenshot

![Plugins](../../docs/screenshots/13_plugins.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_13_plugins
./build/debug/bin/lesson_13_plugins
```

## Explanation

A plugin lets you extend a program without changing it. The program defines an *interface*. Anyone can write a shared
library that implements it and drop the file into a folder. The program finds the file and uses it.

**The interface.** `backend/text_filter_interface.hpp` is the only thing the host and the plugins share. It has two virtual
functions (`name()` and `apply()`) and `Q_DECLARE_INTERFACE` gives it a unique string, the *IID*. The IID includes a version, so
a plugin built for another version is refused.

**The plugins.** `uppercase_filter` and `reverse_filter` are separate targets made with `qt_add_plugin`. Each has a class that
inherits `QObject` and the interface, and marks itself with `Q_PLUGIN_METADATA(IID ... FILE "....json")` and
`Q_INTERFACES(...)`. The JSON file is read from the library without running any plugin code. Both plugins are written to
`plugins/lesson13` in the build folder.

**The host.** `PluginManager` lists the files in the folder, asks `QPluginLoader` for each root object, and
casts it with `qobject_cast<TextFilterInterface*>`. It does not mention any concrete plugin, so adding a third plugin means adding a
file to the folder, not changing this code.

**Errors are normal.** A folder may hold a file that is damaged, built for another Qt version or from a different interface. The
manager collects `errorString()` for each file in `errors`, shows it in the window and goes on. A bad plugin must not stop the program.

**Safety.** A plugin is code that runs inside your program with all its rights. Only load plugins from a folder that
only trusted users can write to. Never search the current directory or a download folder.

**Lifetime.** The manager unloads the libraries in `reload()` and in the destructor, after forgetting the pointers. The objects of
a plugin must not outlive its library.

**The folder.** In the build tree the program finds the plugins at `../plugins/lesson13` next to `bin/`. The environment variable
`TUTORIAL_PLUGIN_DIR` overrides this, which the tests use.

**Test.** The Qt Test program loads the two real plugins, calls them, and checks the error handling with a folder that holds a file
that is only text. The QML test uses the list of plugins in a `ComboBox`. CMake builds the plugins before the tests and the app.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson13
    BACKEND_SOURCES backend/plugin_manager.cpp backend/plugin_manager.hpp
    QML_FILES qml/Main.qml
    BACKEND_TESTS tests/plugin_manager_test.cpp
    QML_TEST_DIR tests)

# The plugins are separate shared libraries. They are written to one folder
# that the program searches. The host knows only the interface.
set(plugin_dir "${CMAKE_BINARY_DIR}/plugins/lesson13")

foreach(plugin IN ITEMS uppercase reverse)
    set(target lesson_13_${plugin}_plugin)
    qt_add_plugin(${target})
    target_sources(${target} PRIVATE
        plugins/${plugin}/${plugin}_filter.cpp plugins/${plugin}/${plugin}_filter.hpp)
    target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(${target} PRIVATE Qt6::Core)
    tutorial_warnings(${target})
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME ${plugin}_filter
        LIBRARY_OUTPUT_DIRECTORY "${plugin_dir}")
    set(plugin_targets ${plugin_targets} ${target})
endforeach()

# Build the plugins together with everything that uses them.
foreach(target IN ITEMS lesson_13_plugins 13_plugins_plugin_manager_test 13_plugins_qml_test)
    add_dependencies(${target} ${plugin_targets})
endforeach()
foreach(test IN ITEMS 13_plugins_smoke 13_plugins_plugin_manager_test 13_plugins_qml_test)
    set_property(TEST ${test} APPEND PROPERTY ENVIRONMENT "TUTORIAL_PLUGIN_DIR=${plugin_dir}")
endforeach()
```

#### `main.cpp`

```cpp
// Lesson 13: Plugins
//
// Extends a program with plugins. The program knows only an interface and
// loads two small plugins from a folder at run time.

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
    engine.loadFromModule("Lesson13", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/plugin_manager.cpp`

```cpp
#include "backend/plugin_manager.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QLibrary>

#include <algorithm>

PluginManager::PluginManager(QObject* parent)
    : QObject{parent}
{
    // The environment variable lets tests and special installs choose the folder.
    m_pluginDir = qEnvironmentVariable(
        "TUTORIAL_PLUGIN_DIR",
        QCoreApplication::applicationDirPath() + QStringLiteral("/../plugins/lesson13"));
    reload();
}

PluginManager::~PluginManager()
{
    unloadAll();
}

QString PluginManager::pluginDir() const
{
    return m_pluginDir;
}

void PluginManager::setPluginDir(const QString& dir)
{
    if (m_pluginDir == dir) {
        return;
    }
    m_pluginDir = dir;
    emit pluginDirChanged();
    reload();
}

QStringList PluginManager::names() const
{
    QStringList result;
    for (const Entry& entry : m_entries) {
        result.append(entry.name);
    }
    return result;
}

QStringList PluginManager::errors() const
{
    return m_errors;
}

void PluginManager::unloadAll()
{
    // Forget the pointers before the libraries are unloaded.
    for (Entry& entry : m_entries) {
        entry.filter = nullptr;
        entry.loader->unload();
    }
    m_entries.clear();
}

void PluginManager::reload()
{
    unloadAll();
    m_errors.clear();

    const QDir dir{m_pluginDir};
    const QStringList files = dir.entryList(QDir::Files, QDir::Name);
    for (const QString& file : files) {
        if (!QLibrary::isLibrary(file)) {
            continue;
        }
        auto loader = std::make_unique<QPluginLoader>(dir.absoluteFilePath(file));
        QObject* root = loader->instance();
        if (root == nullptr) {
            m_errors.append(file + QStringLiteral(": ") + loader->errorString());
            continue;
        }
        auto* filter = qobject_cast<TextFilterInterface*>(root);
        if (filter == nullptr) {
            m_errors.append(file + QStringLiteral(": not a text filter plugin"));
            loader->unload();
            continue;
        }
        m_entries.push_back({std::move(loader), filter, filter->name()});
    }

    std::ranges::sort(m_entries, {}, &Entry::name);
    emit pluginsChanged();
}

QString PluginManager::apply(const QString& name, const QString& text) const
{
    for (const Entry& entry : m_entries) {
        if (entry.name == name) {
            return entry.filter->apply(text);
        }
    }
    return text;
}
```

#### `backend/plugin_manager.hpp`

```cpp
#pragma once

// Finds the plugins in a folder, loads them and offers them to QML. The
// manager works with TextFilterInterface only, so a new plugin file in the
// folder is used without changing or rebuilding the program.

#include "backend/text_filter_interface.hpp"

#include <QObject>
#include <QPluginLoader>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <memory>
#include <vector>

class PluginManager : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString pluginDir READ pluginDir WRITE setPluginDir NOTIFY pluginDirChanged)
    Q_PROPERTY(QStringList names READ names NOTIFY pluginsChanged)
    Q_PROPERTY(QStringList errors READ errors NOTIFY pluginsChanged)

public:
    explicit PluginManager(QObject* parent = nullptr);
    ~PluginManager() override;

    QString pluginDir() const;
    void setPluginDir(const QString& dir);
    QStringList names() const;
    QStringList errors() const;

    Q_INVOKABLE void reload();
    // Runs the plugin with this name. An unknown name returns the text unchanged.
    Q_INVOKABLE QString apply(const QString& name, const QString& text) const;

signals:
    void pluginDirChanged();
    void pluginsChanged();

private:
    struct Entry {
        std::unique_ptr<QPluginLoader> loader;
        TextFilterInterface* filter = nullptr;
        QString name;
    };

    void unloadAll();

    QString m_pluginDir;
    std::vector<Entry> m_entries;
    QStringList m_errors;
};
```

#### `backend/text_filter_interface.hpp`

```cpp
#pragma once

// The interface between the program and its plugins. The program knows only
// this header. Each plugin is a separate shared library that implements it.

#include <QString>
#include <QtPlugin>

class TextFilterInterface {
public:
    virtual ~TextFilterInterface() = default;

    virtual QString name() const = 0;
    virtual QString apply(const QString& text) const = 0;
};

#define TextFilterInterface_iid "org.tutorial.lesson13.TextFilterInterface/1.0"
Q_DECLARE_INTERFACE(TextFilterInterface, TextFilterInterface_iid)
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 560
    height: 440
    visible: true
    title: qsTr("Plugins")
    color: Theme.background

    PluginManager {
        id: plugins
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Text filters")

        AppLabel {
            objectName: "countLabel"
            text: qsTr("%1 plugins found").arg(plugins.names.length)
            muted: true
        }

        TextField {
            id: input

            objectName: "input"
            Layout.fillWidth: true
            text: qsTr("Hello, plugins")
        }

        ComboBox {
            id: filterBox

            objectName: "filterBox"
            Layout.fillWidth: true
            model: plugins.names
        }

        AppLabel {
            objectName: "resultLabel"
            // The program does not know what the plugin does. It only calls it.
            text: plugins.apply(filterBox.currentText, input.text)
            font.pixelSize: 22
            font.bold: true
        }

        AppLabel {
            objectName: "errorLabel"
            visible: plugins.errors.length > 0
            text: plugins.errors.join(", ")
            color: Theme.warning
        }
    }
}
```

#### `tests/plugin_manager_test.cpp`

```cpp
// PluginManager test
//
// Loads the real plugins from the build folder and checks the error handling
// with a folder that contains a file that is not a plugin.

#include "backend/plugin_manager.hpp"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class PluginManagerTest : public QObject {
    Q_OBJECT

private slots:
    void findsBothPluginsInOrder()
    {
        PluginManager manager;
        QVERIFY2(!qEnvironmentVariableIsEmpty("TUTORIAL_PLUGIN_DIR"), "run the test with CTest");
        QCOMPARE(manager.names(), (QStringList{QStringLiteral("Reverse"), QStringLiteral("Uppercase")}));
        QVERIFY(manager.errors().isEmpty());
    }

    void pluginsDoTheirWork()
    {
        PluginManager manager;
        QCOMPARE(manager.apply(QStringLiteral("Uppercase"), QStringLiteral("Hello")), QStringLiteral("HELLO"));
        QCOMPARE(manager.apply(QStringLiteral("Reverse"), QStringLiteral("abc")), QStringLiteral("cba"));
        QCOMPARE(manager.apply(QStringLiteral("Reverse"), QString::fromUtf8("a\xF0\x9F\x98\x80")),
                 QString::fromUtf8("\xF0\x9F\x98\x80" "a"));
    }

    void unknownNameLeavesTheTextAlone()
    {
        PluginManager manager;
        QCOMPARE(manager.apply(QStringLiteral("Nothing"), QStringLiteral("same")), QStringLiteral("same"));
    }

    void brokenFileIsReportedNotFatal()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile broken{dir.filePath(QStringLiteral("broken_filter.so"))};
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("this is not a shared library");
        broken.close();

        PluginManager manager;
        QSignalSpy changed{&manager, &PluginManager::pluginsChanged};
        manager.setPluginDir(dir.path());
        QVERIFY(manager.names().isEmpty());
        QCOMPARE(manager.errors().size(), 1);
        QVERIFY(manager.errors().first().startsWith(QStringLiteral("broken_filter.so")));
        QVERIFY(changed.count() >= 1);
    }

    void missingFolderGivesNoPlugins()
    {
        PluginManager manager;
        manager.setPluginDir(QStringLiteral("/this/folder/does/not/exist"));
        QVERIFY(manager.names().isEmpty());
        QVERIFY(manager.errors().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PluginManagerTest)
#include "plugin_manager_test.moc"
```

#### `tests/tst_plugins.qml`

```qml
import QtQuick
import QtTest
import Lesson13

TestCase {
    id: testCase

    name: "Plugins"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_plugins_are_listed_and_used() {
        const window = createTemporaryObject(windowComponent, testCase)
        const box = findChild(window.contentItem, "filterBox")
        const result = findChild(window.contentItem, "resultLabel")
        compare(findChild(window.contentItem, "countLabel").text, "2 plugins found")
        compare(box.count, 2)

        findChild(window.contentItem, "input").text = "abc"
        box.currentIndex = box.find("Uppercase")
        compare(result.text, "ABC")
        box.currentIndex = box.find("Reverse")
        compare(result.text, "cba")
    }
}
```

#### `plugins/reverse/reverse_filter.cpp`

```cpp
#include "plugins/reverse/reverse_filter.hpp"

#include <algorithm>

QString ReverseFilter::name() const
{
    return QStringLiteral("Reverse");
}

QString ReverseFilter::apply(const QString& text) const
{
    // Reverse by code points, so characters outside the basic plane stay intact.
    std::u32string codePoints = text.toStdU32String();
    std::ranges::reverse(codePoints);
    return QString::fromStdU32String(codePoints);
}
```

#### `plugins/reverse/reverse_filter.hpp`

```cpp
#pragma once

// The "Reverse" plugin.

#include "backend/text_filter_interface.hpp"

#include <QObject>

class ReverseFilter : public QObject, public TextFilterInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TextFilterInterface_iid FILE "reverse_filter.json")
    Q_INTERFACES(TextFilterInterface)

public:
    QString name() const override;
    QString apply(const QString& text) const override;
};
```

#### `plugins/reverse/reverse_filter.json`

```json
{ "name": "Reverse" }
```

#### `plugins/uppercase/uppercase_filter.cpp`

```cpp
#include "plugins/uppercase/uppercase_filter.hpp"

QString UppercaseFilter::name() const
{
    return QStringLiteral("Uppercase");
}

QString UppercaseFilter::apply(const QString& text) const
{
    return text.toUpper();
}
```

#### `plugins/uppercase/uppercase_filter.hpp`

```cpp
#pragma once

// The "Uppercase" plugin.

#include "backend/text_filter_interface.hpp"

#include <QObject>

class UppercaseFilter : public QObject, public TextFilterInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID TextFilterInterface_iid FILE "uppercase_filter.json")
    Q_INTERFACES(TextFilterInterface)

public:
    QString name() const override;
    QString apply(const QString& text) const override;
};
```

#### `plugins/uppercase/uppercase_filter.json`

```json
{ "name": "Uppercase" }
```

## Reference

- Headers: `<QPluginLoader>`, `<QtPlugin>`, `<QLibrary>`, `<QDir>`, `<QtQml/qqmlregistration.h>`
- Macros: `Q_DECLARE_INTERFACE`, `Q_PLUGIN_METADATA`, `Q_INTERFACES`
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Test
- CMake: `qt_add_plugin`
- C++ standard: C++23 (`std::ranges::sort` with a member projection)

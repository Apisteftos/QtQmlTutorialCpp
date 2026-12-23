# Lesson 23: Themes

## Goal

Switch between 15 color themes while the program runs, keep the colors in one place, and test that every theme can be read.

## Screenshot

![Themes](../../docs/screenshots/23_themes.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_23_themes
./build/debug/bin/lesson_23_themes
```

## Explanation

A theme is a set of colors, and a good theme system keeps that set in **one place**. Then a new theme is a new line of data and no change in the user interface.
This lesson has 15 themes: Light, Dark, Violet, Green, Dracula, Nord, Solarized Light, Solarized Dark, Monokai, Ocean, Sunset, Rose, Amber, Mint and High contrast. The user can switch between them while the program runs.

![All themes](../../docs/screenshots/themes_gallery.png)

**1. Themes are data** (`core/themes.cpp`). A `Theme` has a name, a flag for dark, and eight named colors: `background`, `surface`, `border`, `text`, `mutedText`, `primary`, `primaryText` and `warning`.
The user interface never asks for "blue". It asks for "the primary color", and the theme says what that is. The colors were chosen for this tutorial. The themes that carry the name of a well known color scheme (Dracula, Nord, Solarized, Monokai) follow
its mood only and are not copies of it.

**2. Themes can be tested** (`core/color.hpp`, `tests/themes_test.cpp`). Because the themes are plain C++ data, a test can check every one of them without a window. The test computes the **contrast ratio** of the WCAG
(the Web Content Accessibility Guidelines) for the pairs that are used for text, and it fails when a theme is hard to read. The limit is 4.5 to 1, the value that WCAG asks for normal text.
You do not need to look at 15 themes to know that none of them has gray text on a gray background. When you add a theme, the test tells you at once if you chose badly.

**3. One singleton for all of QML** (`backend/theme_manager.cpp`). `ThemeManager` has `QML_ELEMENT` and `QML_SINGLETON`. In QML it is just a name: `color: ThemeManager.background`. It holds the index of the current theme, and every color is a property with the
**same** notify signal `themeChanged`. When the theme changes, the program emits one signal, and every binding that uses any color is evaluated again. No code in QML says "change the colors now". A binding, as in lesson 2, does it.
The same class is a `QAbstractListModel` (lesson 10) with the name and four colors of each theme, which is what the list on the left uses.

**4. Standard controls follow the palette** (`qml/Main.qml`). A `Window` has a `palette`. The Qt Quick Controls inside it take their colors from it: `button` and `buttonText` for a `Button`, `base` and `text` for a `TextField`, `highlight` for a selection,
and so on. The window sets the palette from the theme in one place, and the `Button`, `TextField`, `CheckBox`, `Switch`, `Slider` and `ProgressBar` of `PreviewPane.qml` have no color code of their own.
This works with the *Basic* style. Native styles such as the ones of the desktop environment ignore a custom palette on purpose.

**5. Own items use the theme directly.** The rows of the list and the card draw their own rectangles, and they use `ThemeManager.primary` and the others. `Behavior on color { ColorAnimation { ... } }` in `PreviewPane.qml` makes the card fade from one theme to the next.

**6. Try it.** Click a theme in the list, or press **Previous** and **Next**. The program can start with a theme from the environment: `TUTORIAL_THEME=dracula ./build/debug/bin/lesson_23_themes`. This is how the screenshots of the themes are made.

**To add a theme**, add one line to `allThemes()` in `core/themes.cpp`, run the tests, and fix the colors that the contrast test names. The list, the model and the singleton need no change. The tests count 15 themes, so change that number too.

**Saving the choice.** The current theme is not saved. Lesson 14 shows how to keep a setting with `QSettings`. Save `currentIndex` or the name there, and call `selectByName()` at the start.

**Test.** The core test checks the contrast math with known values (black on white is 21, and the gray `#767676` on white is 4.54) and every pair of every theme. The backend test uses `QAbstractItemModelTester`, checks that one theme change sends exactly one
signal, that a wrong index is ignored and that the choice by name ignores upper and lower case. The QML test clicks the buttons and checks that the window color, the palette and the card follow.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson23
    CORE_SOURCES core/color.hpp core/themes.cpp core/themes.hpp
    BACKEND_SOURCES backend/theme_manager.cpp backend/theme_manager.hpp
    QML_FILES qml/Main.qml qml/PreviewPane.qml
    CORE_TESTS tests/themes_test.cpp
    BACKEND_TESTS tests/theme_manager_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 23: Themes
//
// Fifteen color themes that the user can switch at run time.
// Shows themes as data, a contrast test, a QML singleton, the palette of a window and Behavior on color.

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
    engine.loadFromModule("Lesson23", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/theme_manager.cpp`

```cpp
#include "backend/theme_manager.hpp"

#include "core/color.hpp"

#include <QtGlobal>

ThemeManager::ThemeManager(QObject* parent)
    : QAbstractListModel{parent}
{
    // The program can start with a theme of your choice. Tests and the screenshots use it.
    const QString wanted = qEnvironmentVariable("TUTORIAL_THEME");
    if (!wanted.isEmpty()) {
        selectByName(wanted);
    }
}

int ThemeManager::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(themes::allThemes().size());
}

QVariant ThemeManager::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const themes::Theme& theme = themes::allThemes()[static_cast<std::size_t>(index.row())];
    switch (role) {
    case Qt::DisplayRole:
    case NameRole: return QString::fromStdString(theme.name);
    case DarkRole: return theme.dark;
    case BackgroundRole: return color(theme.background);
    case SurfaceRole: return color(theme.surface);
    case PrimaryRole: return color(theme.primary);
    case TextRole: return color(theme.text);
    default: return {};
    }
}

QHash<int, QByteArray> ThemeManager::roleNames() const
{
    return {
        {NameRole, "themeName"},
        {DarkRole, "isDark"},
        {BackgroundRole, "swatchBackground"},
        {SurfaceRole, "swatchSurface"},
        {PrimaryRole, "swatchPrimary"},
        {TextRole, "swatchText"},
    };
}

int ThemeManager::currentIndex() const
{
    return m_current;
}

void ThemeManager::setCurrentIndex(int index)
{
    if (index < 0 || index >= rowCount() || index == m_current) {
        return;
    }
    m_current = index;
    emit themeChanged();  // one signal: every color property changes at once
}

QString ThemeManager::name() const
{
    return QString::fromStdString(current().name);
}

bool ThemeManager::dark() const
{
    return current().dark;
}

QColor ThemeManager::background() const
{
    return color(current().background);
}

QColor ThemeManager::surface() const
{
    return color(current().surface);
}

QColor ThemeManager::border() const
{
    return color(current().border);
}

QColor ThemeManager::text() const
{
    return color(current().text);
}

QColor ThemeManager::mutedText() const
{
    return color(current().mutedText);
}

QColor ThemeManager::primary() const
{
    return color(current().primary);
}

QColor ThemeManager::primaryText() const
{
    return color(current().primaryText);
}

QColor ThemeManager::warning() const
{
    return color(current().warning);
}

double ThemeManager::textContrast() const
{
    return themes::contrastRatio(current().text, current().background);
}

void ThemeManager::next()
{
    setCurrentIndex((m_current + 1) % rowCount());
}

void ThemeManager::previous()
{
    setCurrentIndex((m_current + rowCount() - 1) % rowCount());
}

bool ThemeManager::selectByName(const QString& name)
{
    for (int i = 0; i < rowCount(); ++i) {
        if (QString::fromStdString(themes::allThemes()[static_cast<std::size_t>(i)].name).compare(name, Qt::CaseInsensitive) == 0) {
            setCurrentIndex(i);
            return true;
        }
    }
    return false;
}

const themes::Theme& ThemeManager::current() const
{
    return themes::allThemes()[static_cast<std::size_t>(m_current)];
}

QColor ThemeManager::color(const std::string& hex)
{
    return QColor{QString::fromStdString(hex)};
}
```

#### `backend/theme_manager.hpp`

```cpp
#pragma once

// The theme manager. It is a singleton in QML: every QML file can use
// ThemeManager.background, ThemeManager.text and so on, and all of them change
// together when the current theme changes. It is also the list model of the
// themes, for the list on the screen.

#include "core/themes.hpp"

#include <QAbstractListModel>
#include <QColor>
#include <QString>
#include <QtQml/qqmlregistration.h>

class ThemeManager : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY themeChanged)
    Q_PROPERTY(QString name READ name NOTIFY themeChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY themeChanged)
    Q_PROPERTY(QColor background READ background NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)
    Q_PROPERTY(QColor text READ text NOTIFY themeChanged)
    Q_PROPERTY(QColor mutedText READ mutedText NOTIFY themeChanged)
    Q_PROPERTY(QColor primary READ primary NOTIFY themeChanged)
    Q_PROPERTY(QColor primaryText READ primaryText NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(double textContrast READ textContrast NOTIFY themeChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        DarkRole,
        BackgroundRole,
        SurfaceRole,
        PrimaryRole,
        TextRole,
    };

    explicit ThemeManager(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int currentIndex() const;
    // An index outside the list is ignored.
    void setCurrentIndex(int index);
    QString name() const;
    bool dark() const;
    QColor background() const;
    QColor surface() const;
    QColor border() const;
    QColor text() const;
    QColor mutedText() const;
    QColor primary() const;
    QColor primaryText() const;
    QColor warning() const;
    // The contrast ratio of the text on the background, for example 13.5.
    double textContrast() const;

    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // Chooses a theme by its name, without regard to upper and lower case.
    Q_INVOKABLE bool selectByName(const QString& name);

signals:
    void themeChanged();

private:
    const themes::Theme& current() const;
    static QColor color(const std::string& hex);

    int m_current = 0;
};
```

#### `core/color.hpp`

```cpp
#pragma once

// Colors and the contrast between two colors. Plain C++23, no Qt.
//
// The contrast ratio is the one of the Web Content Accessibility Guidelines
// (WCAG): 1 means no contrast, 21 is black on white. Text should have at least 4.5.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace themes {

struct Rgb {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
};

namespace detail {

constexpr std::optional<int> hexDigit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return std::nullopt;
}

inline double linear(std::uint8_t channel)
{
    const double c = channel / 255.0;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

}  // namespace detail

// "#rrggbb" gives a color. Anything else gives nothing.
constexpr std::optional<Rgb> parseHex(std::string_view text)
{
    if (text.size() != 7 || text.front() != '#') {
        return std::nullopt;
    }
    int value[6] = {};
    for (int i = 0; i < 6; ++i) {
        const auto digit = detail::hexDigit(text[static_cast<std::size_t>(i) + 1]);
        if (!digit) {
            return std::nullopt;
        }
        value[i] = *digit;
    }
    return Rgb{static_cast<std::uint8_t>(value[0] * 16 + value[1]), static_cast<std::uint8_t>(value[2] * 16 + value[3]),
               static_cast<std::uint8_t>(value[4] * 16 + value[5])};
}

// How bright the eye sees the color: 0 is black, 1 is white.
inline double luminance(Rgb color)
{
    return 0.2126 * detail::linear(color.red) + 0.7152 * detail::linear(color.green) + 0.0722 * detail::linear(color.blue);
}

inline double contrastRatio(Rgb first, Rgb second)
{
    const double a = luminance(first);
    const double b = luminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

// The contrast of two colors given as "#rrggbb". 0 when one of them is not valid.
inline double contrastRatio(std::string_view first, std::string_view second)
{
    const auto a = parseHex(first);
    const auto b = parseHex(second);
    return a && b ? contrastRatio(*a, *b) : 0.0;
}

}  // namespace themes
```

#### `core/themes.cpp`

```cpp
#include "core/themes.hpp"

namespace themes {

// These colors were chosen for this tutorial. Themes with the name of a well known
// color scheme only follow its mood: dark violet, a blue-gray, a warm dark, and so on.
const std::vector<Theme>& allThemes()
{
    static const std::vector<Theme> list = {
        {"Light", false, "#f4f6f8", "#ffffff", "#c9d1d9", "#1c2733", "#4a5868", "#1f5fbf", "#ffffff", "#b3261e"},
        {"Dark", true, "#14181d", "#1e242b", "#3a444f", "#e6edf3", "#a7b4c2", "#4c8dff", "#0b1220", "#ff7b72"},
        {"Violet", false, "#f3effb", "#ffffff", "#cfc3e8", "#2a1b4d", "#5a4a7e", "#6a3fc8", "#ffffff", "#b3261e"},
        {"Green", false, "#eef6f0", "#ffffff", "#bcd6c4", "#14301f", "#3f5d4a", "#1f7a3d", "#ffffff", "#a8321f"},
        {"Dracula", true, "#282a36", "#343746", "#50536a", "#f2f2f2", "#b8bcd4", "#bd93f9", "#1e1f29", "#ff8080"},
        {"Nord", true, "#2e3440", "#3b4252", "#566074", "#eceff4", "#c0c8d6", "#88c0d0", "#1f2630", "#ff8f8f"},
        {"Solarized Light", false, "#fdf6e3", "#fffaf0", "#d8ceb0", "#073642", "#4f6a70", "#1d6fa5", "#ffffff", "#b22222"},
        {"Solarized Dark", true, "#002b36", "#073642", "#1f5563", "#eee8d5", "#a9b8b5", "#2aa198", "#00212a", "#ff7b6b"},
        {"Monokai", true, "#272822", "#34352d", "#55574a", "#f8f8f2", "#c1c2b0", "#a6e22e", "#1b1c17", "#ff7aa8"},
        {"Ocean", false, "#e8f3f8", "#ffffff", "#b5d3e0", "#0d2b3a", "#3f6275", "#0b6e99", "#ffffff", "#b3261e"},
        {"Sunset", false, "#fff1e8", "#fffaf6", "#f0c9b0", "#3b1d12", "#7a4b38", "#c4501b", "#ffffff", "#9b1c1c"},
        {"Rose", false, "#fdeef3", "#ffffff", "#efc3d3", "#3d1626", "#7a3d55", "#c2185b", "#ffffff", "#8e1b1b"},
        {"Amber", true, "#1f1a12", "#2b2418", "#5a4a2a", "#fbefd5", "#d1bf99", "#ffb300", "#231a00", "#ff8a65"},
        {"Mint", false, "#eafaf4", "#ffffff", "#b3e3d0", "#0f3326", "#3d6b58", "#11806a", "#ffffff", "#b3261e"},
        {"High contrast", true, "#000000", "#000000", "#ffffff", "#ffffff", "#e0e0e0", "#ffff00", "#000000", "#ff6666"},
    };
    return list;
}

}  // namespace themes
```

#### `core/themes.hpp`

```cpp
#pragma once

// The colors of every theme. Plain C++23, no Qt.
//
// A theme is data. It has a few named colors, and the user interface asks for
// them by name. Nothing else about the look is stored here.

#include <string>
#include <vector>

namespace themes {

struct Theme {
    std::string name;
    bool dark = false;
    std::string background;   // the window
    std::string surface;      // cards and input fields
    std::string border;
    std::string text;
    std::string mutedText;    // less important text
    std::string primary;      // buttons and the selected item
    std::string primaryText;  // the text on a primary color
    std::string warning;
};

// All themes, in the order of the list on the screen. The list never changes while the program runs.
const std::vector<Theme>& allThemes();

}  // namespace themes
```

#### `qml/Main.qml`

```qml
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    id: window

    width: 940
    height: 720
    visible: true
    title: qsTr("Themes")
    color: ThemeManager.background

    // The palette of the window is passed on to every control inside it. The
    // standard controls (Button, TextField, CheckBox, ...) take their colors from it,
    // so they follow the theme without any code of their own.
    palette {
        window: ThemeManager.background
        windowText: ThemeManager.text
        base: ThemeManager.surface
        text: ThemeManager.text
        button: ThemeManager.primary
        buttonText: ThemeManager.primaryText
        highlight: ThemeManager.primary
        highlightedText: ThemeManager.primaryText
        placeholderText: ThemeManager.mutedText
        mid: ThemeManager.border
        dark: ThemeManager.primary
        light: ThemeManager.surface
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        ColumnLayout {
            Layout.preferredWidth: 270
            Layout.maximumWidth: 270
            Layout.fillHeight: true
            spacing: 10

            Label {
                text: qsTr("Themes")
                font.pixelSize: 24
                font.bold: true
            }

            ListView {
                id: list

                objectName: "themeList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: ThemeManager
                currentIndex: ThemeManager.currentIndex

                delegate: ItemDelegate {
                    id: row

                    required property int index
                    required property string themeName
                    required property color swatchBackground
                    required property color swatchSurface
                    required property color swatchPrimary
                    required property color swatchText

                    width: ListView.view.width
                    height: 36
                    highlighted: ListView.isCurrentItem
                    onClicked: ThemeManager.currentIndex = index

                    background: Rectangle {
                        radius: 6
                        color: row.highlighted ? ThemeManager.primary : "transparent"
                    }

                    contentItem: RowLayout {
                        spacing: 6

                        Label {
                            Layout.fillWidth: true
                            text: row.themeName
                            color: row.highlighted ? ThemeManager.primaryText : ThemeManager.text
                            elide: Text.ElideRight
                        }

                        // The colors of the theme, as four small squares.
                        Repeater {
                            model: [row.swatchBackground, row.swatchSurface, row.swatchPrimary, row.swatchText]

                            delegate: Rectangle {
                                required property color modelData

                                width: 18
                                height: 18
                                radius: 3
                                color: modelData
                                border.width: 1
                                border.color: ThemeManager.border
                            }
                        }
                    }
                }
            }

            RowLayout {
                spacing: 10

                Button {
                    objectName: "previousButton"
                    text: qsTr("Previous")
                    onClicked: ThemeManager.previous()
                }

                Button {
                    objectName: "nextButton"
                    text: qsTr("Next")
                    onClicked: ThemeManager.next()
                }
            }
        }

        PreviewPane {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
```

#### `qml/PreviewPane.qml`

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A small page that uses the usual kinds of controls and texts, so that a theme can be judged on it.
Rectangle {
    id: pane

    objectName: "card"
    color: ThemeManager.surface
    radius: 10
    border.color: ThemeManager.border

    // A change of theme fades instead of jumping.
    Behavior on color {
        ColorAnimation {
            duration: 200
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 14

        Label {
            objectName: "themeName"
            text: ThemeManager.name
            font.pixelSize: 28
            font.bold: true
        }

        Label {
            objectName: "contrastLabel"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("%1 theme. The contrast of the text on the background is %2 to 1. Text should have at least 4.5.")
                .arg(ThemeManager.dark ? qsTr("Dark") : qsTr("Light")).arg(ThemeManager.textContrast.toFixed(1))
            color: ThemeManager.mutedText
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("This is normal text. It uses the text color of the theme.")
        }

        Label {
            objectName: "warningLabel"
            text: qsTr("This is a warning text.")
            color: ThemeManager.warning
            font.bold: true
        }

        TextField {
            Layout.fillWidth: true
            placeholderText: qsTr("A text field")
        }

        RowLayout {
            spacing: 16

            Button {
                text: qsTr("A button")
            }

            CheckBox {
                text: qsTr("A check box")
                checked: true
            }

            Switch {
                text: qsTr("A switch")
                checked: true
            }
        }

        Slider {
            Layout.fillWidth: true
            value: 0.6
        }

        ProgressBar {
            Layout.fillWidth: true
            value: 0.6
        }

        Item {
            Layout.fillHeight: true
        }
    }
}
```

#### `tests/theme_manager_test.cpp`

```cpp
// ThemeManager test

#include "backend/theme_manager.hpp"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

class ThemeManagerTest : public QObject {
    Q_OBJECT

private slots:
    void theListHasAllThemes()
    {
        ThemeManager manager;
        QAbstractItemModelTester tester{&manager, QAbstractItemModelTester::FailureReportingMode::QtTest};
        QCOMPARE(manager.rowCount(), 15);
        QCOMPARE(manager.data(manager.index(0), ThemeManager::NameRole).toString(), QString{"Light"});
        QCOMPARE(manager.data(manager.index(4), ThemeManager::NameRole).toString(), QString{"Dracula"});
        QVERIFY(manager.data(manager.index(4), ThemeManager::DarkRole).toBool());
        QVERIFY(!manager.data(manager.index(99), ThemeManager::NameRole).isValid());
        QCOMPARE(manager.roleNames().value(ThemeManager::PrimaryRole), QByteArray{"swatchPrimary"});
    }

    void changingTheThemeChangesEveryColorWithOneSignal()
    {
        ThemeManager manager;
        QSignalSpy changed{&manager, &ThemeManager::themeChanged};
        const QColor lightBackground = manager.background();

        manager.setCurrentIndex(4);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(manager.name(), QString{"Dracula"});
        QVERIFY(manager.dark());
        QCOMPARE(manager.background(), QColor{"#282a36"});
        QVERIFY(manager.background() != lightBackground);
        QVERIFY(manager.text() != manager.background());

        manager.setCurrentIndex(4);  // the same theme again: no signal
        QCOMPARE(changed.count(), 1);
    }

    void aWrongIndexIsIgnored()
    {
        ThemeManager manager;
        manager.setCurrentIndex(3);
        QSignalSpy changed{&manager, &ThemeManager::themeChanged};
        manager.setCurrentIndex(-1);
        manager.setCurrentIndex(15);
        manager.setCurrentIndex(1000);
        QCOMPARE(manager.currentIndex(), 3);
        QCOMPARE(changed.count(), 0);
    }

    void nextAndPreviousGoAround()
    {
        ThemeManager manager;
        manager.previous();
        QCOMPARE(manager.currentIndex(), 14);  // from the first to the last
        manager.next();
        QCOMPARE(manager.currentIndex(), 0);   // from the last to the first
        manager.next();
        QCOMPARE(manager.currentIndex(), 1);
    }

    void selectByNameIgnoresCase()
    {
        ThemeManager manager;
        QVERIFY(manager.selectByName("violet"));
        QCOMPARE(manager.name(), QString{"Violet"});
        QVERIFY(manager.selectByName("HIGH CONTRAST"));
        QVERIFY(!manager.selectByName("no such theme"));
        QCOMPARE(manager.name(), QString{"High contrast"});  // unchanged by the failed call
    }

    void theContrastIsReported()
    {
        ThemeManager manager;
        QVERIFY(manager.textContrast() >= 4.5);
        manager.selectByName("High contrast");
        QVERIFY(qAbs(manager.textContrast() - 21.0) < 0.01);
    }

    void theStartThemeCanBeChosenByTheEnvironment()
    {
        qputenv("TUTORIAL_THEME", "nord");
        ThemeManager chosen;
        QCOMPARE(chosen.name(), QString{"Nord"});
        qputenv("TUTORIAL_THEME", "unknown");
        ThemeManager fallback;
        QCOMPARE(fallback.name(), QString{"Light"});
        qunsetenv("TUTORIAL_THEME");
    }
};

QTEST_GUILESS_MAIN(ThemeManagerTest)
#include "theme_manager_test.moc"
```

#### `tests/themes_test.cpp`

```cpp
// Color and theme test
//
// Checks the contrast math with known values, and checks that every theme
// can be read well. The second part is the reason why themes are data.

#include "common/core/test_support.hpp"
#include "core/color.hpp"
#include "core/themes.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

namespace {

bool near(double a, double b, double tolerance = 0.01)
{
    return std::abs(a - b) < tolerance;
}

}  // namespace

int main()
{
    // Reading colors.
    {
        const auto color = themes::parseHex("#1f5fbf");
        TUTORIAL_CHECK(color.has_value());
        TUTORIAL_CHECK(color->red == 0x1f && color->green == 0x5f && color->blue == 0xbf);
        TUTORIAL_CHECK(themes::parseHex("#FFFFFF").has_value());
        TUTORIAL_CHECK(!themes::parseHex("1f5fbf").has_value());
        TUTORIAL_CHECK(!themes::parseHex("#1f5fb").has_value());
        TUTORIAL_CHECK(!themes::parseHex("#1f5fbg").has_value());
        TUTORIAL_CHECK(!themes::parseHex("").has_value());
    }

    // Known values of the contrast ratio.
    {
        TUTORIAL_CHECK(near(themes::contrastRatio("#000000", "#ffffff"), 21.0));
        TUTORIAL_CHECK(near(themes::contrastRatio("#ffffff", "#000000"), 21.0));  // the order does not matter
        TUTORIAL_CHECK(near(themes::contrastRatio("#777777", "#777777"), 1.0));
        TUTORIAL_CHECK(near(themes::contrastRatio("#767676", "#ffffff"), 4.54));  // the well known gray on white
        TUTORIAL_CHECK(themes::contrastRatio("#nonsense", "#ffffff") == 0.0);
    }

    // The list of themes.
    const auto& all = themes::allThemes();
    TUTORIAL_CHECK(all.size() == 15);

    std::set<std::string> names;
    for (const themes::Theme& theme : all) {
        names.insert(theme.name);
    }
    TUTORIAL_CHECK(names.size() == all.size());  // every name is different
    for (const char* wanted : {"Light", "Dark", "Violet", "Green", "Dracula"}) {
        TUTORIAL_CHECK(names.contains(wanted));
    }

    for (const themes::Theme& theme : all) {
        // Every color is a valid color.
        for (const std::string& hex : {theme.background, theme.surface, theme.border, theme.text, theme.mutedText,
                                       theme.primary, theme.primaryText, theme.warning}) {
            if (!themes::parseHex(hex)) {
                std::println(stderr, "{}: '{}' is not a color", theme.name, hex);
            }
            TUTORIAL_CHECK(themes::parseHex(hex).has_value());
        }

        // Every pair that is used for text has enough contrast.
        const auto enough = [&](const char* what, const std::string& front, const std::string& back) {
            const double ratio = themes::contrastRatio(front, back);
            if (ratio < 4.5) {
                std::println(stderr, "{}: {} has a contrast of only {:.2f}", theme.name, what, ratio);
            }
            TUTORIAL_CHECK(ratio >= 4.5);
        };
        enough("text on background", theme.text, theme.background);
        enough("text on surface", theme.text, theme.surface);
        enough("muted text on background", theme.mutedText, theme.background);
        enough("muted text on surface", theme.mutedText, theme.surface);
        enough("text on primary", theme.primaryText, theme.primary);
        enough("warning on surface", theme.warning, theme.surface);
        enough("warning on background", theme.warning, theme.background);

        // A dark theme has a dark background, a light theme a light one.
        const double brightness = themes::luminance(*themes::parseHex(theme.background));
        TUTORIAL_CHECK(theme.dark == (brightness < 0.2));
    }

    return tutorial::testResult();
}
```

#### `tests/tst_themes.qml`

```qml
import QtQuick
import QtTest
import Lesson23

TestCase {
    id: testCase

    name: "Themes"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function init() {
        ThemeManager.currentIndex = 0
    }

    function test_the_window_follows_the_theme() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        verify(Qt.colorEqual(window.color, "#f4f6f8"))
        compare(findChild(content, "themeName").text, "Light")

        findChild(content, "nextButton").clicked()
        compare(ThemeManager.currentIndex, 1)
        compare(findChild(content, "themeName").text, "Dark")
        verify(Qt.colorEqual(window.color, "#14181d"))
        verify(Qt.colorEqual(window.palette.windowText, "#e6edf3"))

        findChild(content, "previousButton").clicked()
        findChild(content, "previousButton").clicked()
        compare(findChild(content, "themeName").text, "High contrast")

        // The card fades to its new color.
        tryVerify(function () { return Qt.colorEqual(findChild(content, "card").color, "#000000") }, 2000)
    }

    function test_the_list_chooses_a_theme() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "themeList")
        compare(list.count, 15)
        verify(ThemeManager.selectByName("Dracula"))
        compare(list.currentIndex, 4)
        verify(Qt.colorEqual(window.color, "#282a36"))
        const contrast = findChild(window.contentItem, "contrastLabel")
        verify(contrast.text.indexOf("Dark theme") === 0)
    }
}
```

## Reference

- Headers: `<QAbstractListModel>`, `<QColor>`, `<QQuickWindow>`
- QML: `Window.palette`, `Behavior`, `ColorAnimation`, `Qt.colorEqual()`, `QML_SINGLETON`
- Standard: WCAG contrast ratio, `(L1 + 0.05) / (L2 + 0.05)`
- Qt modules: Qt Core, Qt Gui, Qt Qml, Qt Quick, Qt Quick Controls (Basic style), Qt Test
- C++ standard: C++23

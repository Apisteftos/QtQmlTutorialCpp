# Lesson 08: Translations

## Goal

Translate a QML interface with `qsTr`, plural forms and Qt Linguist files, and switch the language while the program runs.

## Screenshot

![Translations](../../docs/screenshots/08_translations.png)

## How to run

```bash
cmake --preset debug -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
cmake --build --preset debug --target lesson_08_translations
./build/debug/bin/lesson_08_translations
```

## Explanation

**Mark the texts.** In QML, wrap every visible text in `qsTr("...")`. The text in English is both the
default and the key that is looked up in the translation. Texts that are the same in every language,
such as the language names, stay plain strings.

**Plurals.** `qsTr("%n task(s) open", "", root.tasks)` has a count as its third argument. `%n` is replaced by
the number and Qt picks the right form for the language. English and German have two forms, Greek also has two.
Some languages have more, for example Polish or Arabic, and the translator sees the right number of fields in
Qt Linguist. Do not build plurals with `if (n == 1)`.

**Qt Linguist files.** `translations/lesson08_<language>.ts` are XML files. They are made and updated from the source
with `lupdate` and edited with Qt Linguist or by hand. In CMake, `qt_add_translations` (called by `tutorial_lesson`
with `TS_FILES`) runs `lrelease` while building and stores the binary `.qm` files in the program's resources under
`/i18n`. Run `cmake --build <build folder> --target update_translations` to refresh the `.ts` files after you change texts.
English also has a `.ts` file, so that its plural forms work.

**Switching at runtime.** `LanguageManager` (C++) loads the `.qm` file into a `QTranslator`, installs it with
`QCoreApplication::installTranslator`, and calls `QQmlEngine::retranslate()`. That makes QML evaluate every
`qsTr()` again, so all bindings show the new language without restarting. The destructor removes the translator.

**The texts for German and Greek need a review.** The translations in this lesson were written without a native
speaker. Please check them before you rely on them.

| English | German | Greek |
| --- | --- | --- |
| Translations | Übersetzungen | Μεταφράσεις |
| Hello! This text is translated while the program runs. | Hallo! Dieser Text wird übersetzt, während das Programm läuft. | Γεια σου! Αυτό το κείμενο μεταφράζεται ενώ το πρόγραμμα τρέχει. |
| Add task | Aufgabe hinzufügen | Προσθήκη εργασίας |
| Language | Sprache | Γλώσσα |
| %n task open (1) | %n Aufgabe offen | %n εργασία σε εκκρεμότητα |
| %n tasks open (other) | %n Aufgaben offen | %n εργασίες σε εκκρεμότητα |

**Test.** The Qt Test program checks the compiled translations and the plural forms for each language. The Greek
text is only compared with the expected word for "Language" and checked to have two different plural forms. The QML test
switches the language by clicking the buttons and compares the texts.

## Full source

#### `CMakeLists.txt`

```cmake
tutorial_lesson(
    URI Lesson08
    BACKEND_SOURCES backend/language_manager.cpp backend/language_manager.hpp
    QML_FILES qml/Main.qml
    TS_FILES translations/lesson08_en.ts translations/lesson08_de.ts translations/lesson08_el.ts
    BACKEND_TESTS tests/language_manager_test.cpp
    QML_TEST_DIR tests)
```

#### `main.cpp`

```cpp
// Lesson 08: Translations
//
// Shows texts in English, German and Greek and switches the language at runtime
// with qsTr(), plural forms and Qt Linguist files.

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
    engine.loadFromModule("Lesson08", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
```

#### `backend/language_manager.cpp`

```cpp
#include "backend/language_manager.hpp"

#include <QCoreApplication>
#include <QQmlEngine>

LanguageManager::LanguageManager(QObject* parent)
    : QObject{parent}
{
    setLanguage(QStringLiteral("en"));
}

LanguageManager::~LanguageManager()
{
    QCoreApplication::removeTranslator(&m_translator);
}

QString LanguageManager::language() const
{
    return m_language;
}

QStringList LanguageManager::languages() const
{
    return {QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("el")};
}

bool LanguageManager::load(const QString& code)
{
    QCoreApplication::removeTranslator(&m_translator);
    if (!m_translator.load(QStringLiteral(":/i18n/lesson08_%1.qm").arg(code))) {
        return false;
    }
    return QCoreApplication::installTranslator(&m_translator);
}

void LanguageManager::setLanguage(const QString& code)
{
    if (code == m_language || !languages().contains(code)) {
        return;
    }
    if (!load(code)) {
        qWarning("The translation for \"%s\" could not be loaded", qPrintable(code));
        return;
    }
    m_language = code;
    // QML does not notice a new translator by itself.
    if (QQmlEngine* engine = qmlEngine(this)) {
        engine->retranslate();
    }
    emit languageChanged();
}
```

#### `backend/language_manager.hpp`

```cpp
#pragma once

// Loads the translation of the chosen language and tells the QML engine to
// evaluate every qsTr() again. The translations are compiled into the
// program from the .ts files.

#include <QObject>
#include <QStringList>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

class LanguageManager : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QStringList languages READ languages CONSTANT)

public:
    explicit LanguageManager(QObject* parent = nullptr);
    ~LanguageManager() override;

    QString language() const;
    // Accepts one of languages(). Other codes are ignored.
    void setLanguage(const QString& code);
    QStringList languages() const;

signals:
    void languageChanged();

private:
    bool load(const QString& code);

    QTranslator m_translator;
    QString m_language;
};
```

#### `qml/Main.qml`

```qml
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property int tasks: 1

    width: 560
    height: 420
    visible: true
    title: qsTr("Translations")
    color: Theme.background

    LanguageManager {
        id: languageManager
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Translations")

        AppLabel {
            objectName: "helloLabel"
            text: qsTr("Hello! This text is translated while the program runs.")
        }

        // %n is replaced by the number, and the form depends on the number and the language.
        AppLabel {
            objectName: "tasksLabel"
            text: qsTr("%n task(s) open", "", root.tasks)
        }

        AppButton {
            objectName: "addButton"
            text: qsTr("Add task")
            onClicked: root.tasks += 1
        }

        AppLabel {
            text: qsTr("Language")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            // Language names are not translated: each one is written in its own language.
            AppButton {
                objectName: "enButton"
                text: "English"
                onClicked: languageManager.language = "en"
            }

            AppButton {
                objectName: "deButton"
                text: "Deutsch"
                onClicked: languageManager.language = "de"
            }

            AppButton {
                objectName: "elButton"
                text: "\u0395\u03BB\u03BB\u03B7\u03BD\u03B9\u03BA\u03AC"
                onClicked: languageManager.language = "el"
            }
        }
    }
}
```

#### `tests/language_manager_test.cpp`

```cpp
// LanguageManager test
//
// Checks that the compiled translations are found and that the plural forms
// are right for each language.

#include "backend/language_manager.hpp"

#include <QCoreApplication>
#include <QSignalSpy>
#include <QTest>

namespace {
QString translated(const char* text, int n = -1)
{
    return QCoreApplication::translate("Main", text, nullptr, n);
}
}  // namespace

class LanguageManagerTest : public QObject {
    Q_OBJECT

private slots:
    void startsInEnglish()
    {
        LanguageManager manager;
        QCOMPARE(manager.language(), QStringLiteral("en"));
        QCOMPARE(translated("%n task(s) open", 1), QStringLiteral("1 task open"));
        QCOMPARE(translated("%n task(s) open", 3), QStringLiteral("3 tasks open"));
    }

    void german()
    {
        LanguageManager manager;
        QSignalSpy spy{&manager, &LanguageManager::languageChanged};
        manager.setLanguage(QStringLiteral("de"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(translated("Language"), QStringLiteral("Sprache"));
        QCOMPARE(translated("%n task(s) open", 1), QStringLiteral("1 Aufgabe offen"));
        QCOMPARE(translated("%n task(s) open", 2), QStringLiteral("2 Aufgaben offen"));
    }

    void greek()
    {
        LanguageManager manager;
        manager.setLanguage(QStringLiteral("el"));
        QCOMPARE(translated("Language"), QString::fromUtf8("\u0393\u03bb\u03ce\u03c3\u03c3\u03b1"));
        QVERIFY(translated("%n task(s) open", 1) != translated("%n task(s) open", 2));
    }

    void unknownLanguageIsIgnored()
    {
        LanguageManager manager;
        manager.setLanguage(QStringLiteral("de"));
        manager.setLanguage(QStringLiteral("xx"));
        QCOMPARE(manager.language(), QStringLiteral("de"));
    }

    void translatorIsRemovedWithTheManager()
    {
        {
            LanguageManager manager;
            manager.setLanguage(QStringLiteral("de"));
        }
        QCOMPARE(translated("Language"), QStringLiteral("Language"));
    }
};

QTEST_GUILESS_MAIN(LanguageManagerTest)
#include "language_manager_test.moc"
```

#### `tests/tst_translations.qml`

```qml
import QtQuick
import QtTest
import Lesson08

TestCase {
    id: testCase

    name: "Translations"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_switching_the_language_at_runtime() {
        const window = createTemporaryObject(windowComponent, testCase)
        const hello = findChild(window.contentItem, "helloLabel")
        const tasks = findChild(window.contentItem, "tasksLabel")
        compare(tasks.text, "1 task open")

        findChild(window.contentItem, "deButton").clicked()
        compare(window.title, "\u00dcbersetzungen")
        compare(tasks.text, "1 Aufgabe offen")
        verify(hello.text.startsWith("Hallo!"))

        findChild(window.contentItem, "addButton").clicked()
        compare(tasks.text, "2 Aufgaben offen")

        findChild(window.contentItem, "enButton").clicked()
        compare(tasks.text, "2 tasks open")
        compare(window.title, "Translations")
    }
}
```

#### `translations/lesson08_de.ts`

```xml
<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="de" sourcelanguage="en">
<context>
    <name>Main</name>
    <message>
        <location filename="../qml/Main.qml" line="+13"/>
        <location line="+10"/>
        <source>Translations</source>
        <translation>Übersetzungen</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Hello! This text is translated while the program runs.</source>
        <translation>Hallo! Dieser Text wird übersetzt, während das Programm läuft.</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Add task</source>
        <translation>Aufgabe hinzufügen</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Language</source>
        <translation>Sprache</translation>
    </message>
    <message numerus="yes">
        <location line="-10"/>
        <source>%n task(s) open</source>
        <translation>
            <numerusform>%n Aufgabe offen</numerusform>
            <numerusform>%n Aufgaben offen</numerusform>
        </translation>
    </message>
</context>
</TS>
```

#### `translations/lesson08_el.ts`

```xml
<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="el" sourcelanguage="en">
<context>
    <name>Main</name>
    <message>
        <location filename="../qml/Main.qml" line="+13"/>
        <location line="+10"/>
        <source>Translations</source>
        <translation>Μεταφράσεις</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Hello! This text is translated while the program runs.</source>
        <translation>Γεια σου! Αυτό το κείμενο μεταφράζεται ενώ το πρόγραμμα τρέχει.</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Add task</source>
        <translation>Προσθήκη εργασίας</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Language</source>
        <translation>Γλώσσα</translation>
    </message>
    <message numerus="yes">
        <location line="-10"/>
        <source>%n task(s) open</source>
        <translation>
            <numerusform>%n εργασία σε εκκρεμότητα</numerusform>
            <numerusform>%n εργασίες σε εκκρεμότητα</numerusform>
        </translation>
    </message>
</context>
</TS>
```

#### `translations/lesson08_en.ts`

```xml
<?xml version="1.0" encoding="utf-8"?>
<!DOCTYPE TS>
<TS version="2.1" language="en" sourcelanguage="en">
<context>
    <name>Main</name>
    <message>
        <location filename="../qml/Main.qml" line="+13"/>
        <location line="+10"/>
        <source>Translations</source>
        <translation>Translations</translation>
    </message>
    <message>
        <location line="+4"/>
        <source>Hello! This text is translated while the program runs.</source>
        <translation>Hello! This text is translated while the program runs.</translation>
    </message>
    <message>
        <location line="+11"/>
        <source>Add task</source>
        <translation>Add task</translation>
    </message>
    <message>
        <location line="+5"/>
        <source>Language</source>
        <translation>Language</translation>
    </message>
    <message numerus="yes">
        <location line="-10"/>
        <source>%n task(s) open</source>
        <translation>
            <numerusform>%n task open</numerusform>
            <numerusform>%n tasks open</numerusform>
        </translation>
    </message>
</context>
</TS>
```

## Reference

- Headers: `<QTranslator>`, `<QCoreApplication>`, `<QQmlEngine>`, `<QtQml/qqmlregistration.h>`
- Functions: `qsTr` (QML), `QCoreApplication::installTranslator`, `QQmlEngine::retranslate`
- Tools: `lupdate`, `lrelease`, Qt Linguist
- Qt modules: Qt Core, Qt Qml, Qt Quick, Qt Linguist Tools (build time)
- CMake: `qt_add_translations`
- C++ standard: C++23

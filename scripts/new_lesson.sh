#!/usr/bin/env bash
# Creates a new lesson that builds and passes a test.
#
#   scripts/new_lesson.sh <number> <name>
#
# Example: scripts/new_lesson.sh 23 my_topic   creates lessons/23_my_topic
# The name uses lowercase letters, digits and underscores.
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <number> <name>" >&2
    exit 1
fi

root=$(cd "$(dirname "$0")/.." && pwd)
if ! [[ "$1" =~ ^[0-9]{1,2}$ ]]; then
    echo "The number must have one or two digits." >&2
    exit 1
fi
if ! [[ "$2" =~ ^[a-z][a-z0-9_]*$ ]]; then
    echo "The name must be lowercase letters, digits and underscores, starting with a letter." >&2
    exit 1
fi

number=$(printf '%02d' "$((10#$1))")
name=$2
folder="$root/lessons/${number}_${name}"
title=$(echo "$name" | tr '_' ' ')
title="$(tr '[:lower:]' '[:upper:]' <<< "${title:0:1}")${title:1}"

if compgen -G "$root/lessons/${number}_*" > /dev/null; then
    echo "A lesson with the number $number already exists." >&2
    exit 1
fi

mkdir -p "$folder/qml" "$folder/tests"

cat > "$folder/CMakeLists.txt" <<CMAKE
tutorial_lesson(
    URI Lesson${number}
    QML_FILES qml/Main.qml
    QML_TEST_DIR tests)
CMAKE

cat > "$folder/main.cpp" <<CPP
// Lesson ${number}: ${title}
//
// Describe the one idea of this lesson here.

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
    engine.loadFromModule("Lesson${number}", "Main");

    tutorial::installAutomation(app, engine);
    return app.exec();
}
CPP

cat > "$folder/qml/Main.qml" <<QML
import QtQuick
import Tutorial.Ui

Window {
    width: 520
    height: 320
    visible: true
    title: qsTr("${title}")
    color: Theme.background

    Card {
        anchors.centerIn: parent
        width: 400
        title: qsTr("${title}")

        AppLabel {
            text: qsTr("Replace this text with your lesson.")
            muted: true
        }
    }
}
QML

cat > "$folder/tests/tst_${name}.qml" <<QML
import QtQuick
import QtTest
import Lesson${number}

TestCase {
    id: testCase

    name: "${title}"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_window_is_visible() {
        const window = createTemporaryObject(windowComponent, testCase)
        verify(window !== null)
        compare(window.visible, true)
    }
}
QML

cat > "$folder/${name}_example.md" <<MD
# Lesson ${number}: ${title}

## Goal

Describe what the reader learns.

## Screenshot

![${title}](../../docs/screenshots/${number}_${name}.png)

## How to run

\`\`\`bash
cmake --build build/debug --target lesson_${number}_${name}
./build/debug/bin/lesson_${number}_${name}
\`\`\`

## Explanation

Explain the idea in plain words.

## Source

#### \`CMakeLists.txt\`

\`\`\`cmake
\`\`\`

#### \`main.cpp\`

\`\`\`cpp
\`\`\`

#### \`qml/Main.qml\`

\`\`\`qml
\`\`\`

#### \`tests/tst_${name}.qml\`

\`\`\`qml
\`\`\`

## Reference

- Qt modules: Qt Quick
- C++ standard: C++23
MD

"$root/scripts/check_md_sources.sh" --update > /dev/null

echo "Created lessons/${number}_${name}"
echo "Next: configure again, build, run the tests, and write the md file."

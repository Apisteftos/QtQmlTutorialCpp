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

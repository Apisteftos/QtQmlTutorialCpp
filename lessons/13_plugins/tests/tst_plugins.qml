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

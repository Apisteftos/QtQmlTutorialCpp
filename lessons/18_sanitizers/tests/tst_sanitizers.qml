import QtQuick
import QtTest
import Lesson18

TestCase {
    id: testCase

    name: "Sanitizers"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_all_problems_are_listed() {
        const window = createTemporaryObject(windowComponent, testCase)
        compare(findChild(window.contentItem, "problemList").count, 7)
        verify(findChild(window.contentItem, "buildLabel").text.indexOf("This build uses:") === 0)
    }
}

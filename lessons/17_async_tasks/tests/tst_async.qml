import QtQuick
import QtTest
import Lesson17

TestCase {
    id: testCase

    name: "AsyncTasks"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_result_is_shown_when_the_count_ends() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "resultLabel")
        // The window starts a count of three million numbers at once.
        tryVerify(function () { return label.text.indexOf("216816 primes in") === 0 }, 30000)
        verify(findChild(window.contentItem, "startButton").enabled)
        compare(findChild(window.contentItem, "progressBar").value, 1)
    }

    function test_cancel() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "resultLabel")
        tryVerify(function () { return findChild(window.contentItem, "startButton").enabled }, 30000)

        // One thread and ten million numbers take long enough to cancel.
        findChild(window.contentItem, "coresBox").checked = false
        findChild(window.contentItem, "limitBox").currentIndex = 2
        findChild(window.contentItem, "startButton").clicked()
        tryVerify(function () { return findChild(window.contentItem, "cancelButton").enabled }, 2000)
        findChild(window.contentItem, "cancelButton").clicked()
        tryCompare(label, "text", "Canceled", 20000)
    }
}

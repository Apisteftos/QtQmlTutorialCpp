import QtQuick
import QtTest
import Lesson16

TestCase {
    id: testCase

    name: "Threads"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_search_runs_and_stops_with_the_buttons() {
        const window = createTemporaryObject(windowComponent, testCase)
        const count = findChild(window.contentItem, "countLabel")
        const state = findChild(window.contentItem, "stateLabel")
        tryVerify(function () { return count.text.indexOf("Primes found: 0") !== 0 }, 5000)
        compare(state.text, "Searching in a worker thread")

        findChild(window.contentItem, "pauseButton").clicked()
        tryCompare(state, "text", "Paused", 2000)

        findChild(window.contentItem, "stopButton").clicked()
        tryCompare(state, "text", "Stopped", 2000)
        verify(findChild(window.contentItem, "startButton").enabled)
    }
}

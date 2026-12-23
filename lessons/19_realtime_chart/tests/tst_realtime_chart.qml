import QtQuick
import QtTest
import Lesson19

TestCase {
    id: testCase

    name: "RealTimeChart"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function numberIn(label) {
        return parseInt(label.text.match(/\d+/)[0])
    }

    function test_the_chart_fills_and_the_buttons_work() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const state = findChild(content, "stateLabel")
        const received = findChild(content, "receivedLabel")
        const chart = findChild(content, "chart")

        tryVerify(function () { return numberIn(received) > 20 }, 5000)
        tryVerify(function () { return chart.pointCount > 10 }, 5000)
        verify(state.text.indexOf("200") >= 0)

        findChild(content, "rate50Button").clicked()
        tryVerify(function () { return findChild(content, "stateLabel").text.indexOf("50 samples") >= 0 }, 2000)

        findChild(content, "startStopButton").clicked()
        tryCompare(state, "text", "Stopped", 2000)
        const frozen = numberIn(received)
        wait(60)
        compare(numberIn(received), frozen)

        findChild(content, "startStopButton").clicked()
        tryVerify(function () { return state.text !== "Stopped" }, 2000)
    }

    function test_a_frozen_ui_shows_dropped_samples() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const dropped = findChild(content, "droppedLabel")
        findChild(content, "rate1000Button").clicked()
        tryVerify(function () { return numberIn(findChild(content, "receivedLabel")) > 10 }, 5000)
        compare(numberIn(dropped), 0)
        for (let attempt = 0; attempt < 10 && numberIn(dropped) === 0; ++attempt) {
            findChild(content, "stallButton").clicked()
            wait(40)
        }
        verify(numberIn(dropped) > 0)
    }
}

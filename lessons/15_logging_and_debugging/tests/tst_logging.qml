import QtQuick
import QtTest
import Lesson15

TestCase {
    id: testCase

    name: "LoggingAndDebugging"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_invalid_value_is_logged_and_shown() {
        const window = createTemporaryObject(windowComponent, testCase)
        const slider = findChild(window.contentItem, "slider")
        slider.value = -10
        ignoreWarning(new RegExp("ignored invalid value"))
        findChild(window.contentItem, "processButton").clicked()
        tryVerify(function () { return window.logCenter.messages.length >= 1 })
        verify(window.logCenter.messages[0].indexOf("[lesson15.sensor] warning: ignored invalid value") === 0)
        compare(findChild(window.contentItem, "processedLabel").text, "Processed: 0")
    }

    function test_valid_value_counts() {
        const window = createTemporaryObject(windowComponent, testCase)
        findChild(window.contentItem, "slider").value = 20
        findChild(window.contentItem, "processButton").clicked()
        compare(findChild(window.contentItem, "processedLabel").text, "Processed: 1")
    }

    function test_qml_category_follows_the_rules() {
        const window = createTemporaryObject(windowComponent, testCase)
        const center = window.logCenter
        findChild(window.contentItem, "qmlLogButton").clicked()
        tryVerify(function () { return center.messages.length >= 1 })
        verify(center.messages[0].indexOf("[lesson15.ui] info: button pressed") === 0)
    }
}

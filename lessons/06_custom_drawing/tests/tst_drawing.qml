import QtQuick
import QtTest
import Lesson06

TestCase {
    id: testCase

    name: "CustomDrawing"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_all_gauges_follow_the_value() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.value = 40
        compare(findChild(window.contentItem, "canvasGauge").value, 40)
        compare(findChild(window.contentItem, "shapeGauge").value, 40)
        compare(findChild(window.contentItem, "paintedGauge").value, 40)
    }

    function test_painted_gauge_limits_value() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.value = 250
        compare(findChild(window.contentItem, "paintedGauge").value, 100)
    }
}

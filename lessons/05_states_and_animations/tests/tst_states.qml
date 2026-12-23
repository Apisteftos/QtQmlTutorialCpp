import QtQuick
import QtTest
import Lesson05

TestCase {
    id: testCase

    name: "StatesAndAnimations"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_state_follows_the_condition() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        compare(panel.state, "")
        window.expanded = true
        compare(panel.state, "expanded")
        window.expanded = false
        compare(panel.state, "")
    }

    function test_transition_animates_the_size() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        compare(panel.width, 120)
        window.expanded = true
        // The size is still on its way right after the change.
        verify(panel.width < 400)
        tryCompare(panel, "width", 400, 3000)
        tryCompare(panel, "height", 180, 3000)
    }

    function test_behavior_animates_opacity() {
        const window = createTemporaryObject(windowComponent, testCase)
        const panel = findChild(window.contentItem, "panel")
        findChild(window.contentItem, "fadeButton").clicked()
        verify(panel.opacity > 0.3)
        tryCompare(panel, "opacity", 0.3, 3000)
    }
}

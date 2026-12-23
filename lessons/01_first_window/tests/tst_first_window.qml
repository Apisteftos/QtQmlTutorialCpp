import QtQuick
import QtTest
import Lesson01

TestCase {
    id: testCase

    name: "FirstWindow"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_window_is_visible_with_title() {
        const window = createTemporaryObject(windowComponent, testCase)
        verify(window !== null)
        compare(window.title, "First window")
        compare(window.visible, true)
    }

    function test_button_counts_clicks() {
        const window = createTemporaryObject(windowComponent, testCase)
        const button = findChild(window.contentItem, "clickButton")
        const label = findChild(window.contentItem, "counterLabel")
        compare(label.text, "Clicks: 0")

        button.clicked()
        button.clicked()
        compare(window.clicks, 2)
        compare(label.text, "Clicks: 2")
    }
}

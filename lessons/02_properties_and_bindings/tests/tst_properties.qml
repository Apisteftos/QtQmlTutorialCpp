import QtQuick
import QtTest
import Lesson02

TestCase {
    id: testCase

    name: "PropertiesAndBindings"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_square_follows_side() {
        const window = createTemporaryObject(windowComponent, testCase)
        const square = findChild(window.contentItem, "square")
        const label = findChild(window.contentItem, "areaLabel")
        window.side = 100
        compare(square.width, 100)
        compare(square.height, 100)
        compare(label.text, "Side 100, area 10000")
        window.side = 180
        compare(window.area, 32400)
    }

    function test_assignment_breaks_and_qt_binding_restores() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "areaLabel")
        const button = findChild(window.contentItem, "freezeButton")

        button.clicked()
        compare(label.text, "Frozen")
        window.side = 50
        compare(label.text, "Frozen")

        button.clicked()
        compare(label.text, "Side 50, area 2500")
        window.side = 60
        compare(label.text, "Side 60, area 3600")
    }
}

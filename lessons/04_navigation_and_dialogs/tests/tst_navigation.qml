import QtQuick
import QtTest
import Lesson04

TestCase {
    id: testCase

    name: "NavigationAndDialogs"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_stack_push_and_pop() {
        const window = createTemporaryObject(windowComponent, testCase)
        const stack = findChild(window.contentItem, "stack")
        compare(stack.depth, 1)

        findChild(stack, "bookButton").clicked()
        compare(stack.depth, 2)
        tryCompare(findChild(stack, "detailText"), "visible", true)

        findChild(stack, "backButton").clicked()
        tryCompare(stack, "depth", 1)
    }

    function test_tabs_switch_pages() {
        const window = createTemporaryObject(windowComponent, testCase)
        const tabs = window.header
        compare(tabs.currentIndex, 0)
        tabs.currentIndex = 1
        verify(findChild(window.contentItem, "confirmButton").visible)
    }

    function test_confirm_dialog_reports_the_answer() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.header.currentIndex = 1
        const label = findChild(window.contentItem, "resultLabel")
        findChild(window.contentItem, "confirmButton").clicked()
        const dialog = findChild(window.contentItem, "dialogsPage").confirmDialog
        tryCompare(dialog, "opened", true)
        dialog.accept()
        compare(label.text, "You chose Yes.")
    }

    function test_file_dialog_result_is_shown() {
        const window = createTemporaryObject(windowComponent, testCase)
        window.header.currentIndex = 1
        const label = findChild(window.contentItem, "resultLabel")
        findChild(window.contentItem, "dialogsPage").fileChosen("file:///tmp/example.txt")
        compare(label.text, "File: example.txt")
    }
}

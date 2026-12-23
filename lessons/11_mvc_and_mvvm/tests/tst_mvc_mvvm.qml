import QtQuick
import QtTest
import Lesson11

TestCase {
    id: testCase

    name: "MvcAndMvvm"
    width: 640
    height: 480
    visible: true
    when: windowShown

    Component {
        id: mvcComponent

        MvcView {
            width: 640
            height: 480
        }
    }

    Component {
        id: mvvmComponent

        MvvmView {
            width: 640
            height: 480
        }
    }

    // Both views must behave the same. The same steps run on each of them.
    function exercise(view) {
        const list = findChild(view, "list")
        const input = findChild(view, "input")
        const add = findChild(view, "addButton")
        const summary = findChild(view, "summaryLabel")

        compare(list.count, 2)
        compare(summary.text, "1 of 2 tasks open")
        compare(add.enabled, false)

        input.forceActiveFocus()
        keyClick(Qt.Key_X)
        compare(add.enabled, true)
        add.clicked()
        compare(list.count, 3)
        compare(input.text, "")
        compare(add.enabled, false)
        compare(summary.text, "2 of 3 tasks open")

        tryVerify(function () { return findChild(list.contentItem, "doneBox") !== null })
        findChild(list.contentItem, "doneBox").toggled()
        // The first task is now done, like the second one. Clearing removes both.
        findChild(view, "clearButton").clicked()
        compare(list.count, 1)
    }

    function test_mvc_view() {
        exercise(createTemporaryObject(mvcComponent, testCase))
    }

    function test_mvvm_view() {
        exercise(createTemporaryObject(mvvmComponent, testCase))
    }
}

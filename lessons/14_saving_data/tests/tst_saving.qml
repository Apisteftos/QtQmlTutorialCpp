import QtQuick
import QtTest
import Lesson14

TestCase {
    id: testCase

    name: "SavingData"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    // Every window of the test uses the temporary data folder, because the
    // environment variable of the test is ":temporary:".
    function test_add_list_and_remove() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        const status = findChild(window.contentItem, "statusLabel")
        compare(list.count, 0)

        findChild(window.contentItem, "titleField").text = "Milk"
        findChild(window.contentItem, "bodyField").text = "two bottles"
        findChild(window.contentItem, "addButton").clicked()
        compare(list.count, 1)
        compare(status.text, "1 note(s)")

        findChild(window.contentItem, "addButton").clicked()
        compare(status.text, "A note needs a title")

        tryVerify(function () { return findChild(list.contentItem, "removeButton") !== null })
        findChild(list.contentItem, "removeButton").clicked()
        compare(list.count, 0)
    }
}

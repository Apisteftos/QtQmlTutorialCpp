import QtQuick
import QtTest
import Lesson21

TestCase {
    id: testCase

    name: "RestClient"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_the_buttons_show_every_kind_of_result() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const status = findChild(content, "statusLabel")
        const list = findChild(content, "bookList")

        // The first load starts by itself.
        tryCompare(status, "text", "Loaded 3 book(s)", 5000)
        compare(list.count, 3)

        findChild(content, "titleInput").text = "Added in a test"
        findChild(content, "addButton").clicked()
        tryCompare(status, "text", "Added: Added in a test", 5000)
        compare(list.count, 4)

        findChild(content, "missingButton").clicked()
        tryVerify(function () { return status.text.indexOf("404") >= 0 }, 5000)
        findChild(content, "failButton").clicked()
        tryVerify(function () { return status.text.indexOf("500") >= 0 }, 5000)
        findChild(content, "garbageButton").clicked()
        tryVerify(function () { return status.text.indexOf("not valid JSON") >= 0 }, 5000)

        // Cancel is only possible while a request runs.
        const cancel = findChild(content, "cancelButton")
        compare(cancel.enabled, false)
        findChild(content, "slowButton").clicked()
        tryCompare(cancel, "enabled", true, 2000)
        cancel.clicked()
        tryCompare(status, "text", "The request was cancelled", 2000)
        tryCompare(cancel, "enabled", false, 2000)

        findChild(content, "serverButton").clicked()
        findChild(content, "loadButton").clicked()
        tryVerify(function () { return status.text.indexOf("Could not reach") >= 0 }, 5000)
    }
}

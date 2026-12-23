import QtQuick
import QtTest
import Lesson10

TestCase {
    id: testCase

    name: "ModelsAndViews"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_list_shows_all_books_and_filters() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        compare(list.count, 4)

        findChild(window.contentItem, "searchField").text = "lem"
        compare(list.count, 1)
        compare(findChild(window.contentItem, "summaryLabel").text,
                "Showing 1 of 4 books, 1541 pages in total")

        findChild(window.contentItem, "searchField").text = ""
        compare(list.count, 4)
    }

    function test_add_and_remove() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "list")
        findChild(window.contentItem, "addButton").clicked()
        compare(list.count, 5)

        // The delegates are created for the visible rows.
        tryVerify(function () { return findChild(list.contentItem, "removeButton") !== null })
        findChild(list.contentItem, "removeButton").clicked()
        compare(list.count, 4)
    }
}

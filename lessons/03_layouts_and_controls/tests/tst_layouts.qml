import QtQuick
import QtTest
import Lesson03

TestCase {
    id: testCase

    name: "LayoutsAndControls"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function test_summary_follows_the_controls() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "summaryLabel")
        compare(label.text, "(no title), (no author), Novel, 200 pages, not read yet")

        findChild(window.contentItem, "titleField").text = "Dune"
        findChild(window.contentItem, "authorField").text = "Herbert"
        findChild(window.contentItem, "genreBox").currentIndex = 1
        findChild(window.contentItem, "pagesBox").value = 412
        findChild(window.contentItem, "readCheck").checked = true
        compare(label.text, "Dune, Herbert, Science, 412 pages, read")
    }

    function test_clear_resets_everything() {
        const window = createTemporaryObject(windowComponent, testCase)
        findChild(window.contentItem, "titleField").text = "Dune"
        findChild(window.contentItem, "readCheck").checked = true
        findChild(window.contentItem, "clearButton").clicked()
        compare(findChild(window.contentItem, "titleField").text, "")
        compare(findChild(window.contentItem, "readCheck").checked, false)
    }
}

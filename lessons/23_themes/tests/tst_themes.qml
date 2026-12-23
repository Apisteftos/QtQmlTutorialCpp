import QtQuick
import QtTest
import Lesson23

TestCase {
    id: testCase

    name: "Themes"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function init() {
        ThemeManager.currentIndex = 0
    }

    function test_the_window_follows_the_theme() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        verify(Qt.colorEqual(window.color, "#f4f6f8"))
        compare(findChild(content, "themeName").text, "Light")

        findChild(content, "nextButton").clicked()
        compare(ThemeManager.currentIndex, 1)
        compare(findChild(content, "themeName").text, "Dark")
        verify(Qt.colorEqual(window.color, "#14181d"))
        verify(Qt.colorEqual(window.palette.windowText, "#e6edf3"))

        findChild(content, "previousButton").clicked()
        findChild(content, "previousButton").clicked()
        compare(findChild(content, "themeName").text, "High contrast")

        // The card fades to its new color.
        tryVerify(function () { return Qt.colorEqual(findChild(content, "card").color, "#000000") }, 2000)
    }

    function test_the_list_chooses_a_theme() {
        const window = createTemporaryObject(windowComponent, testCase)
        const list = findChild(window.contentItem, "themeList")
        compare(list.count, 15)
        verify(ThemeManager.selectByName("Dracula"))
        compare(list.currentIndex, 4)
        verify(Qt.colorEqual(window.color, "#282a36"))
        const contrast = findChild(window.contentItem, "contrastLabel")
        verify(contrast.text.indexOf("Dark theme") === 0)
    }
}

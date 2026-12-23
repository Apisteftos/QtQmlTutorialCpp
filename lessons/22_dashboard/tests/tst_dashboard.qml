import QtQuick
import QtTest
import Lesson22

TestCase {
    id: testCase

    name: "Dashboard"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    // Finds all items with the given objectName below `parent`.
    function findAll(parent, name) {
        let result = []
        for (let i = 0; i < parent.children.length; ++i) {
            const child = parent.children[i]
            if (child.objectName === name) {
                result.push(child)
            }
            result = result.concat(findAll(child, name))
        }
        return result
    }

    function test_the_cards_show_values_and_the_buttons_work() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem

        tryVerify(function () { return findAll(content, "sensorCard").length === 4 }, 5000)
        const readings = findAll(content, "readingLabel")
        compare(readings.length, 4)
        tryVerify(function () { return readings[1].text.indexOf("hPa") > 0 && parseFloat(readings[1].text) > 900 }, 5000)

        const summary = findChild(content, "summaryLabel")
        verify(summary.text.indexOf("Alarms:") === 0)

        const run = findChild(content, "runButton")
        compare(run.text, "Pause")
        run.clicked()
        tryCompare(run, "text", "Resume", 2000)
        const frozen = readings[0].text
        wait(120)
        compare(readings[0].text, frozen)
        run.clicked()
        tryCompare(run, "text", "Pause", 2000)
        tryVerify(function () { return readings[0].text !== frozen }, 5000)
    }

    function test_the_report_button_writes_a_report() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const report = findChild(content, "reportLabel")
        compare(report.text, "No report yet")
        findChild(content, "exportButton").clicked()
        tryCompare(report, "text", "Report saved as report.csv", 5000)
    }
}

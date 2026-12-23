import QtQuick
import QtTest
import Lesson09

TestCase {
    id: testCase

    name: "Bridge"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    Component {
        id: modelComponent

        SensorViewModel {}
    }

    function test_cpp_type_can_be_created_in_qml() {
        const model = createTemporaryObject(modelComponent, testCase)
        verify(model !== null)
        compare(model.sampleCount, 0)
        model.sampleNow()
        compare(model.sampleCount, 1)
        compare(SensorViewModel.Fahrenheit, 1)
    }

    function test_unit_button_switches_the_text() {
        const window = createTemporaryObject(windowComponent, testCase)
        const label = findChild(window.contentItem, "temperatureLabel")
        const button = findChild(window.contentItem, "unitButton")
        verify(label.text.endsWith("°C"))
        button.clicked()
        verify(label.text.endsWith("°F"))
        button.clicked()
        verify(label.text.endsWith("°C"))
    }

    function test_run_button_toggles_running() {
        const window = createTemporaryObject(windowComponent, testCase)
        const button = findChild(window.contentItem, "runButton")
        compare(button.text, "Stop")
        button.clicked()
        compare(button.text, "Start")
    }
}

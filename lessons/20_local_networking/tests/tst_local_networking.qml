import QtQuick
import QtTest
import Lesson20

TestCase {
    id: testCase

    name: "LocalNetworking"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    function logText(content) {
        const view = findChild(content, "logView")
        const lines = []
        for (let i = 0; i < view.model.length; ++i) {
            lines.push(view.model[i])
        }
        return lines.join("\n")
    }

    function test_the_conversation_and_the_buttons() {
        const window = createTemporaryObject(windowComponent, testCase)
        const content = window.contentItem
        const client = findChild(content, "clientLabel")

        // The window starts the server and the client by itself and sends a first line.
        tryCompare(client, "text", "Client: connected", 5000)
        tryVerify(function () { return logText(content).indexOf("Client received: echo: HELLO FROM THE CLIENT") >= 0 }, 5000)

        const input = findChild(content, "input")
        input.text = "second line"
        findChild(content, "sendButton").clicked()
        tryVerify(function () { return logText(content).indexOf("echo: SECOND LINE") >= 0 }, 5000)
        compare(input.text, "")

        findChild(content, "connectButton").clicked()
        tryCompare(client, "text", "Client: not connected", 5000)

        findChild(content, "closedPortButton").clicked()
        tryVerify(function () { return logText(content).indexOf("Client error") >= 0 }, 5000)

        findChild(content, "startServerButton").clicked()
        tryCompare(findChild(content, "serverLabel"), "text", "Server: not listening", 5000)
    }
}

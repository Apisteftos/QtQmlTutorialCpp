import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 640
    visible: true
    title: qsTr("Local networking")
    color: Theme.background

    NetworkViewModel {
        id: network
    }

    // Start everything once, so the log shows a complete conversation.
    Component.onCompleted: {
        network.startServer()
        network.connectClient()
    }

    Connections {
        target: network

        function onClientConnectedChanged() {
            if (network.clientConnected && !hello.sent) {
                hello.sent = true
                network.send(qsTr("hello from the client"))
            }
        }
    }

    QtObject {
        id: hello

        property bool sent: false
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Server and client on 127.0.0.1")

        AppLabel {
            objectName: "serverLabel"
            text: network.serverListening
                  ? qsTr("Server: listening on port %1, %2 client(s)").arg(network.serverPort).arg(network.serverClients)
                  : qsTr("Server: not listening")
        }

        AppLabel {
            objectName: "clientLabel"
            text: network.clientConnected ? qsTr("Client: connected") : qsTr("Client: not connected")
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f8fafc"
            border.color: Theme.border
            clip: true

            ListView {
                id: logView

                objectName: "logView"
                anchors.fill: parent
                anchors.margins: 8
                model: network.log
                clip: true
                // The newest line is at the bottom.
                onCountChanged: positionViewAtEnd()

                delegate: Text {
                    required property string modelData

                    width: ListView.view.width
                    text: modelData
                    color: Theme.text
                    font.pixelSize: 14
                    wrapMode: Text.WordWrap
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            TextField {
                id: input

                objectName: "input"
                Layout.fillWidth: true
                placeholderText: qsTr("A line to send")
                font.pixelSize: Theme.fontSize
                onAccepted: sendButton.clicked()
            }

            AppButton {
                id: sendButton

                objectName: "sendButton"
                text: qsTr("Send")
                onClicked: {
                    network.send(input.text)
                    input.clear()
                }
            }
        }

        RowLayout {
            spacing: Theme.spacing

            AppButton {
                objectName: "startServerButton"
                text: network.serverListening ? qsTr("Stop server") : qsTr("Start server")
                onClicked: network.serverListening ? network.stopServer() : network.startServer()
            }

            AppButton {
                objectName: "connectButton"
                text: network.clientConnected ? qsTr("Disconnect") : qsTr("Connect")
                onClicked: network.clientConnected ? network.disconnectClient() : network.connectClient()
            }

            AppButton {
                objectName: "closedPortButton"
                text: qsTr("Try a closed port")
                onClicked: network.connectToClosedPort()
            }
        }

        AppLabel {
            text: qsTr("Only 127.0.0.1 is used. Other computers cannot reach this server.")
            muted: true
        }
    }
}

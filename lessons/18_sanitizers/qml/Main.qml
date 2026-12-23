pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    width: 760
    height: 560
    visible: true
    title: qsTr("Sanitizers")
    color: Theme.background

    BuildInfo {
        id: build
    }

    ListModel {
        id: problems

        ListElement { tool: "ASan"; name: "heap_buffer_overflow"; text: "Writes behind the end of a heap array" }
        ListElement { tool: "ASan"; name: "use_after_free"; text: "Uses a pointer after the vector moved" }
        ListElement { tool: "ASan"; name: "use_after_scope"; text: "Uses a variable after its scope ended" }
        ListElement { tool: "ASan"; name: "memory_leak"; text: "Never deletes what new created" }
        ListElement { tool: "ASan"; name: "dangling_qobject"; text: "Uses a child after its parent deleted it" }
        ListElement { tool: "TSan"; name: "data_race"; text: "Two threads change one int" }
        ListElement { tool: "TSan"; name: "lock_order_inversion"; text: "Two mutexes locked in opposite orders" }
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Sanitizer demos")

        AppLabel {
            objectName: "buildLabel"
            text: qsTr("This build uses: %1. Demo programs in this build: %2")
                  .arg(build.sanitizer).arg(build.demosEnabled ? qsTr("yes") : qsTr("no"))
            muted: true
        }

        ListView {
            id: list

            objectName: "problemList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 4
            model: problems

            delegate: RowLayout {
                id: row

                required property string tool
                required property string name
                required property string text

                width: list.width

                AppLabel {
                    text: row.tool
                    font.bold: true
                    Layout.fillWidth: false
                    Layout.preferredWidth: 48
                }
                AppLabel {
                    text: row.name
                    font.family: "monospace"
                    Layout.fillWidth: false
                    Layout.preferredWidth: 230
                }
                AppLabel {
                    text: row.text
                    muted: true
                }
            }
        }

        AppLabel {
            text: qsTr("Build with: cmake --preset asan -DBUILD_SANITIZER_DEMOS=ON  (or the tsan preset)")
            muted: true
        }
    }
}

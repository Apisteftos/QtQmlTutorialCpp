import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    readonly property string summary: {
        const pages = qsTr("%1 pages").arg(pagesBox.value)
        const state = readCheck.checked ? qsTr("read") : qsTr("not read yet")
        const title = titleField.text.length > 0 ? titleField.text : qsTr("(no title)")
        return qsTr("%1, %2, %3, %4, %5").arg(title).arg(authorField.text.length > 0 ? authorField.text : qsTr("(no author)"))
                                          .arg(genreBox.currentText).arg(pages).arg(state)
    }

    width: 600
    height: 460
    visible: true
    title: qsTr("Layouts and controls")
    color: Theme.background

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("New book")

        // A grid with two columns: a label and its control.
        GridLayout {
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing
            Layout.fillWidth: true

            AppLabel { text: qsTr("Title") }
            TextField {
                id: titleField

                objectName: "titleField"
                Layout.fillWidth: true
                placeholderText: qsTr("Book title")
            }

            AppLabel { text: qsTr("Author") }
            TextField {
                id: authorField

                objectName: "authorField"
                Layout.fillWidth: true
                placeholderText: qsTr("Author name")
            }

            AppLabel { text: qsTr("Genre") }
            ComboBox {
                id: genreBox

                objectName: "genreBox"
                Layout.fillWidth: true
                model: [qsTr("Novel"), qsTr("Science"), qsTr("History")]
            }

            AppLabel { text: qsTr("Pages") }
            SpinBox {
                id: pagesBox

                objectName: "pagesBox"
                from: 1
                to: 3000
                value: 200
                editable: true
            }

            AppLabel { text: qsTr("Status") }
            CheckBox {
                id: readCheck

                objectName: "readCheck"
                text: qsTr("I have read it")
            }
        }

        // A row: the free space between the items goes to the spacer.
        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: root.summary
                muted: true
            }
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true

            Item { Layout.fillWidth: true }
            AppButton {
                objectName: "clearButton"
                text: qsTr("Clear")
                onClicked: {
                    titleField.clear()
                    authorField.clear()
                    genreBox.currentIndex = 0
                    pagesBox.value = 200
                    readCheck.checked = false
                }
            }
        }
    }
}

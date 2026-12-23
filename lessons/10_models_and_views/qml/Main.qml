pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    width: 640
    height: 520
    visible: true
    title: qsTr("Models and views")
    color: Theme.background

    BookModel {
        id: books
    }

    // The proxy is the model of the view. It filters the books.
    BookProxyModel {
        id: visibleBooks

        sourceModel: books
        searchText: searchField.text
    }

    Card {
        anchors.fill: parent
        anchors.margins: Theme.padding
        title: qsTr("Books")

        TextField {
            id: searchField

            objectName: "searchField"
            Layout.fillWidth: true
            placeholderText: qsTr("Search title or author")
        }

        ListView {
            id: list

            objectName: "list"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: visibleBooks

            // One delegate is created for each visible row, and it is reused
            // when the user scrolls.
            delegate: Rectangle {
                id: row

                required property int index
                required property string title
                required property string author
                required property int pages
                required property bool read

                width: list.width
                height: 56
                radius: Theme.radius
                color: Theme.background

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: Theme.spacing

                    ColumnLayout {
                        spacing: 0
                        Layout.fillWidth: true

                        AppLabel {
                            text: row.title
                            font.bold: true
                        }
                        AppLabel {
                            text: qsTr("%1, %2 pages").arg(row.author).arg(row.pages)
                            muted: true
                        }
                    }

                    CheckBox {
                        objectName: "readBox"
                        text: qsTr("Read")
                        checked: row.read
                        // Assigning to the role calls setData() of the model.
                        onToggled: list.model.setData(list.model.index(row.index, 0), checked, BookModel.ReadRole)
                    }

                    AppButton {
                        objectName: "removeButton"
                        text: qsTr("Remove")
                        onClicked: visibleBooks.removeBook(row.index)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true

            AppLabel {
                objectName: "summaryLabel"
                text: qsTr("Showing %1 of %2 books, %3 pages in total")
                      .arg(visibleBooks.count).arg(books.count).arg(books.totalPages)
                muted: true
                Layout.fillWidth: true
            }

            AppButton {
                objectName: "addButton"
                text: qsTr("Add book")
                onClicked: books.add(qsTr("Book %1").arg(books.count + 1), qsTr("Unknown"), 100)
            }
        }
    }
}

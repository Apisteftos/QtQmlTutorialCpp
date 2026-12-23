pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Window {
    id: window

    width: 940
    height: 720
    visible: true
    title: qsTr("Themes")
    color: ThemeManager.background

    // The palette of the window is passed on to every control inside it. The
    // standard controls (Button, TextField, CheckBox, ...) take their colors from it,
    // so they follow the theme without any code of their own.
    palette {
        window: ThemeManager.background
        windowText: ThemeManager.text
        base: ThemeManager.surface
        text: ThemeManager.text
        button: ThemeManager.primary
        buttonText: ThemeManager.primaryText
        highlight: ThemeManager.primary
        highlightedText: ThemeManager.primaryText
        placeholderText: ThemeManager.mutedText
        mid: ThemeManager.border
        dark: ThemeManager.primary
        light: ThemeManager.surface
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 20

        ColumnLayout {
            Layout.preferredWidth: 270
            Layout.maximumWidth: 270
            Layout.fillHeight: true
            spacing: 10

            Label {
                text: qsTr("Themes")
                font.pixelSize: 24
                font.bold: true
            }

            ListView {
                id: list

                objectName: "themeList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: ThemeManager
                currentIndex: ThemeManager.currentIndex

                delegate: ItemDelegate {
                    id: row

                    required property int index
                    required property string themeName
                    required property color swatchBackground
                    required property color swatchSurface
                    required property color swatchPrimary
                    required property color swatchText

                    width: ListView.view.width
                    height: 36
                    highlighted: ListView.isCurrentItem
                    onClicked: ThemeManager.currentIndex = index

                    background: Rectangle {
                        radius: 6
                        color: row.highlighted ? ThemeManager.primary : "transparent"
                    }

                    contentItem: RowLayout {
                        spacing: 6

                        Label {
                            Layout.fillWidth: true
                            text: row.themeName
                            color: row.highlighted ? ThemeManager.primaryText : ThemeManager.text
                            elide: Text.ElideRight
                        }

                        // The colors of the theme, as four small squares.
                        Repeater {
                            model: [row.swatchBackground, row.swatchSurface, row.swatchPrimary, row.swatchText]

                            delegate: Rectangle {
                                required property color modelData

                                width: 18
                                height: 18
                                radius: 3
                                color: modelData
                                border.width: 1
                                border.color: ThemeManager.border
                            }
                        }
                    }
                }
            }

            RowLayout {
                spacing: 10

                Button {
                    objectName: "previousButton"
                    text: qsTr("Previous")
                    onClicked: ThemeManager.previous()
                }

                Button {
                    objectName: "nextButton"
                    text: qsTr("Next")
                    onClicked: ThemeManager.next()
                }
            }
        }

        PreviewPane {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}

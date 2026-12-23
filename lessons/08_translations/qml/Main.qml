import QtQuick
import QtQuick.Layouts
import Tutorial.Ui

Window {
    id: root

    property int tasks: 1

    width: 560
    height: 420
    visible: true
    title: qsTr("Translations")
    color: Theme.background

    LanguageManager {
        id: languageManager
    }

    Card {
        anchors.centerIn: parent
        width: 460
        title: qsTr("Translations")

        AppLabel {
            objectName: "helloLabel"
            text: qsTr("Hello! This text is translated while the program runs.")
        }

        // %n is replaced by the number, and the form depends on the number and the language.
        AppLabel {
            objectName: "tasksLabel"
            text: qsTr("%n task(s) open", "", root.tasks)
        }

        AppButton {
            objectName: "addButton"
            text: qsTr("Add task")
            onClicked: root.tasks += 1
        }

        AppLabel {
            text: qsTr("Language")
            muted: true
        }

        RowLayout {
            spacing: Theme.spacing

            // Language names are not translated: each one is written in its own language.
            AppButton {
                objectName: "enButton"
                text: "English"
                onClicked: languageManager.language = "en"
            }

            AppButton {
                objectName: "deButton"
                text: "Deutsch"
                onClicked: languageManager.language = "de"
            }

            AppButton {
                objectName: "elButton"
                text: "\u0395\u03BB\u03BB\u03B7\u03BD\u03B9\u03BA\u03AC"
                onClicked: languageManager.language = "el"
            }
        }
    }
}

pragma Singleton
import QtQuick

// Colors, sizes and spacing used by every lesson.
QtObject {
    readonly property color background: "#f2f5f8"
    readonly property color surface: "#ffffff"
    readonly property color border: "#ccd5de"
    readonly property color text: "#1c2733"
    readonly property color mutedText: "#4f5f6f"
    readonly property color primary: "#1f5fbf"
    readonly property color primaryHover: "#2a70d8"
    readonly property color primaryPressed: "#174c9a"
    readonly property color primaryText: "#ffffff"
    readonly property color focusRing: "#e08a00"
    readonly property color warning: "#b3261e"

    readonly property int spacing: 12
    readonly property int padding: 20
    readonly property int radius: 8
    readonly property int fontSize: 15
    readonly property int headingSize: 24
}

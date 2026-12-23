pragma Singleton
import QtQuick

// A singleton: one shared object for the whole program. It is created on the
// first use, and every file that imports the module sees the same colors.
QtObject {
    readonly property color accent: "#1f5fbf"
    readonly property color success: "#1b7a43"
    readonly property color text: "#1c2733"
    readonly property color surface: "#ffffff"
    readonly property color border: "#ccd5de"
}

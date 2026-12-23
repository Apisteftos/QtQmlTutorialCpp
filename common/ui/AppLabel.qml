import QtQuick
import QtQuick.Layouts

// A text with the theme font. Set heading or muted to change the look.
Text {
    property bool heading: false
    property bool muted: false

    color: muted ? Theme.mutedText : Theme.text
    font.pixelSize: heading ? Theme.headingSize : Theme.fontSize
    font.bold: heading
    wrapMode: Text.WordWrap
    Layout.fillWidth: true
}

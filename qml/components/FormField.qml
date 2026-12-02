// A labelled text box. The label sits above the box so it stays visible
// while typing, which is easier to read on small screens.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

ColumnLayout {
    id: field
    property alias label: labelText.text
    property alias text: input.text
    property alias placeholderText: input.placeholderText
    property alias inputMethodHints: input.inputMethodHints
    property alias inputMask: input.inputMask
    property alias readOnly: input.readOnly
    property alias input: input
    property string prefix: ""
    property string helperText: ""
    property bool large: false

    signal accepted()

    spacing: 6
    Layout.fillWidth: true

    Text {
        id: labelText
        font.pixelSize: Theme.fontSmall + 1
        font.weight: Font.DemiBold
        color: Theme.text
    }

    TextField {
        id: input
        Layout.fillWidth: true
        implicitHeight: field.large ? 64 : Theme.touchTarget + 4
        font.pixelSize: field.large ? 30 : Theme.fontBody
        font.weight: field.large ? Font.DemiBold : Font.Normal
        color: Theme.text
        placeholderTextColor: "#7A8781"
        leftPadding: field.prefix.length > 0 ? (field.large ? 40 : 30) : 14
        rightPadding: 14
        selectByMouse: true
        Accessible.name: field.label
        onAccepted: field.accepted()

        background: Rectangle {
            radius: Theme.smallRadius
            color: input.readOnly ? Theme.surfaceMuted : Theme.surface
            border.width: input.activeFocus ? 2 : 1
            border.color: input.activeFocus ? Theme.primary : Theme.border
        }

        Text {
            visible: field.prefix.length > 0
            text: field.prefix
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            font: input.font
            color: Theme.textMuted
        }
    }

    Text {
        visible: field.helperText.length > 0
        text: field.helperText
        font.pixelSize: Theme.fontSmall
        color: Theme.textMuted
        wrapMode: Text.WordWrap
        Layout.fillWidth: true
    }
}

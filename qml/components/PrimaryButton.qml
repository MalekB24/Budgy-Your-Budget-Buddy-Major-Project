// A large, easy-to-tap button with an optional icon.
// style: "filled" (main action), "outline" (secondary), or "danger".
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Button {
    id: control
    property string iconName: ""
    property string style: "filled"

    readonly property color mainColor: style === "danger" ? Theme.expense : Theme.primary
    readonly property bool filled: style !== "outline"

    implicitHeight: Theme.touchTarget + 4
    leftPadding: 18
    rightPadding: 18
    font.pixelSize: Theme.fontBody
    font.weight: Font.DemiBold
    Accessible.name: text

    contentItem: RowLayout {
        spacing: 8
        Item { Layout.fillWidth: true }
        AppIcon {
            visible: control.iconName.length > 0
            name: control.iconName
            size: 20
            color: control.filled ? Theme.textOnPrimary : control.mainColor
        }
        Text {
            text: control.text
            font: control.font
            color: control.filled ? Theme.textOnPrimary : control.mainColor
            elide: Text.ElideRight
        }
        Item { Layout.fillWidth: true }
    }

    background: Rectangle {
        radius: Theme.smallRadius
        color: !control.enabled ? Theme.border
             : control.filled ? (control.down ? Qt.darker(control.mainColor, 1.2) : control.mainColor)
             : (control.down ? Theme.surfaceMuted : Theme.surface)
        border.width: control.filled ? 0 : 1.5
        border.color: control.mainColor
        opacity: control.enabled ? 1 : 0.6
    }
}

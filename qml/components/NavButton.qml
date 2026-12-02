// One item of the navigation bar (bottom bar on phones, side rail on desktop).
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

AbstractButton {
    id: control
    property string iconName
    property bool selected: false
    property int badgeCount: 0

    implicitHeight: 64
    implicitWidth: 80
    Accessible.name: text + (badgeCount > 0 ? ", " + badgeCount + " alerts" : "")
    Accessible.role: Accessible.PageTab

    contentItem: ColumnLayout {
        spacing: 4

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 60
            implicitHeight: 32
            radius: 16
            color: control.selected ? Theme.primarySoft : "transparent"

            AppIcon {
                anchors.centerIn: parent
                name: control.iconName
                size: 22
                color: control.selected ? Theme.primaryDark : Theme.textMuted
            }

            // Small red counter so budget alerts are visible from any screen.
            Rectangle {
                visible: control.badgeCount > 0
                width: 18
                height: 18
                radius: 9
                color: Theme.expense
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.rightMargin: 6
                anchors.topMargin: -3
                Text {
                    anchors.centerIn: parent
                    text: control.badgeCount
                    color: "white"
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: control.text
            font.pixelSize: 12
            font.weight: control.selected ? Font.Bold : Font.Medium
            color: control.selected ? Theme.primaryDark : Theme.textMuted
        }
    }
}

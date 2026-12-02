// Shows a budget status as icon + words + colour, e.g. "⚠ Over budget".
import QtQuick
import QtQuick.Layouts
import Budgy

Rectangle {
    id: badge
    property string status: "ontrack"
    property string label: "On track"

    implicitWidth: row.implicitWidth + 20
    implicitHeight: 30
    radius: height / 2
    color: Theme.statusSoftColor(status)
    Accessible.name: "Status: " + label

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 5
        AppIcon {
            name: Theme.statusIcon(badge.status)
            size: 16
            strokeWidth: 2.4
            color: Theme.statusColor(badge.status)
        }
        Text {
            text: badge.label
            font.pixelSize: Theme.fontSmall
            font.weight: Font.Bold
            color: Theme.statusColor(badge.status)
        }
    }
}

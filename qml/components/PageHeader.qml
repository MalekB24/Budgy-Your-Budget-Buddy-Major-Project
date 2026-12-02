// Title area at the top of each screen, with room for buttons on the right.
import QtQuick
import QtQuick.Layouts
import Budgy

Item {
    id: header
    property string title
    property string subtitle
    default property alias actions: actionRow.data

    Layout.fillWidth: true
    implicitHeight: Math.max(textColumn.implicitHeight, actionRow.implicitHeight) + 24

    ColumnLayout {
        id: textColumn
        anchors.left: parent.left
        anchors.right: actionRow.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            text: header.title
            font.pixelSize: 28
            font.weight: Font.Bold
            color: Theme.text
            elide: Text.ElideRight
            Layout.fillWidth: true
            Accessible.role: Accessible.Heading
        }
        Text {
            visible: header.subtitle.length > 0
            text: header.subtitle
            font.pixelSize: Theme.fontBody - 1
            color: Theme.textMuted
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
    }

    Row {
        id: actionRow
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
    }
}

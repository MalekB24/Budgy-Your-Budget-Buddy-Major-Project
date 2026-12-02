// A white rounded box used to group content on every screen.
// "default property alias" means anything placed inside a Card in another
// file is added to the ColumnLayout below.
import QtQuick
import QtQuick.Layouts
import Budgy

Rectangle {
    id: card
    default property alias content: column.data
    property int padding: 18
    property alias spacing: column.spacing

    color: Theme.surface
    radius: Theme.radius
    border.color: Theme.border
    border.width: 1
    implicitHeight: column.implicitHeight + padding * 2
    Layout.fillWidth: true

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: card.padding
        spacing: 12
    }
}

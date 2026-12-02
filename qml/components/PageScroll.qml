// A scrolling area whose content is centred and never wider than
// Theme.contentMaxWidth, so screens look good on phones and wide windows.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Flickable {
    id: flick
    default property alias content: column.data
    property int bottomPadding: 96

    clip: true
    contentWidth: width
    contentHeight: column.implicitHeight + 20 + bottomPadding
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { }

    ColumnLayout {
        id: column
        width: Math.min(flick.width - 32, Theme.contentMaxWidth)
        x: (flick.width - width) / 2
        y: 8
        spacing: Theme.spacing
    }
}

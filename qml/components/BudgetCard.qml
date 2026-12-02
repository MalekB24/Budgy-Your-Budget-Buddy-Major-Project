// Shows one category budget: status, progress bar, spent, and remaining.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Card {
    id: card
    // "budget" is one map from BudgyController::budgetsForMonth().
    property var budget: ({})
    property bool showActions: false
    property bool compact: false
    signal editRequested(string category, string limitInput)
    signal deleteRequested(string category)

    padding: compact ? 14 : 18
    spacing: compact ? 8 : 10
    // A thicker coloured border on alerts, in addition to the badge text.
    border.width: budget.isAlert ? 2 : 1
    border.color: budget.isAlert ? Theme.statusColor(budget.status) : Theme.border

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Text {
            text: card.budget.category || ""
            font.pixelSize: card.compact ? Theme.fontBody : 18
            font.weight: Font.Bold
            color: Theme.text
            elide: Text.ElideRight
            Layout.fillWidth: true
        }
        StatusBadge {
            status: card.budget.status || "ontrack"
            label: card.budget.statusLabel || ""
        }
    }

    // Progress bar. The fill stops at 100%; the percent text shows the real value.
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: card.compact ? 8 : 12
        radius: height / 2
        color: Theme.surfaceMuted
        Accessible.role: Accessible.ProgressBar
        Accessible.name: (card.budget.percent || 0) + " percent of budget used"

        Rectangle {
            width: parent.width * (card.budget.progress || 0)
            height: parent.height
            radius: parent.radius
            color: Theme.statusColor(card.budget.status)
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Text {
            text: "Spent " + (card.budget.spentText || "") + " of " + (card.budget.limitText || "")
            font.pixelSize: Theme.fontSmall + 1
            color: Theme.textMuted
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        Text {
            text: (card.budget.percent || 0) + "%"
            font.pixelSize: Theme.fontSmall + 1
            font.weight: Font.DemiBold
            color: Theme.text
        }
    }

    Text {
        text: card.budget.remainingText || ""
        font.pixelSize: card.compact ? Theme.fontBody - 1 : Theme.fontBody
        font.weight: Font.DemiBold
        color: card.budget.status === "exceeded" ? Theme.expense : Theme.text
    }

    // Easy-to-read warning sentence from AlertSystem when the limit is reached or passed.
    Rectangle {
        visible: !card.compact && card.budget.isAlert === true
        Layout.fillWidth: true
        implicitHeight: alertText.implicitHeight + 20
        radius: Theme.smallRadius
        color: Theme.statusSoftColor(card.budget.status)

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 8
            AppIcon {
                Layout.alignment: Qt.AlignTop
                name: "alert"
                size: 18
                color: Theme.statusColor(card.budget.status)
            }
            Text {
                id: alertText
                text: card.budget.alertMessage || ""
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSmall + 1
                color: Theme.text
                Layout.fillWidth: true
            }
        }
    }

    RowLayout {
        visible: card.showActions
        Layout.fillWidth: true
        spacing: 8
        PrimaryButton {
            text: "Edit limit"
            iconName: "edit"
            style: "outline"
            implicitHeight: 44
            Layout.fillWidth: true
            onClicked: card.editRequested(card.budget.category, card.budget.limitInput)
        }
        PrimaryButton {
            text: "Remove"
            iconName: "trash"
            style: "outline"
            implicitHeight: 44
            Layout.fillWidth: true
            onClicked: card.deleteRequested(card.budget.category)
        }
    }
}

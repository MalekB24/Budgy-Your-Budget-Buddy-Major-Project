// One transaction in a list. Income and expenses differ by icon, sign
// (+ / −), the words "Income"/"Expense", and colour.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Item {
    id: row
    // "item" is one map from BudgyController::transactionToMap().
    property var item: ({})
    property bool showDelete: false
    signal deleteRequested(int index, string description)

    implicitHeight: 72
    Layout.fillWidth: true
    Accessible.name: item.typeLabel + ", " + item.description + ", " + item.amountText + ", " + item.dateLabel

    RowLayout {
        anchors.fill: parent
        spacing: 12

        Rectangle {
            Layout.preferredWidth: 44
            Layout.preferredHeight: 44
            radius: 22
            color: row.item.isIncome ? Theme.incomeSoft : Theme.expenseSoft
            AppIcon {
                anchors.centerIn: parent
                name: row.item.isIncome ? "income" : "expense"
                size: 20
                color: row.item.isIncome ? Theme.income : Theme.expense
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3
            Text {
                text: row.item.description || ""
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
                color: Theme.text
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
            Text {
                text: (row.item.category || "") + "  ·  " + (row.item.dateLabel || "")
                font.pixelSize: Theme.fontSmall
                color: Theme.textMuted
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
        }

        ColumnLayout {
            spacing: 3
            Text {
                Layout.alignment: Qt.AlignRight
                text: row.item.amountText || ""
                font.pixelSize: Theme.fontBody
                font.weight: Font.Bold
                color: row.item.isIncome ? Theme.income : Theme.expense
            }
            Text {
                Layout.alignment: Qt.AlignRight
                text: row.item.typeLabel || ""
                font.pixelSize: 12
                color: Theme.textMuted
            }
        }

        ToolButton {
            visible: row.showDelete
            Layout.preferredWidth: Theme.touchTarget
            Layout.preferredHeight: Theme.touchTarget
            Accessible.name: "Delete " + row.item.description
            onClicked: row.deleteRequested(row.item.index, row.item.description)
            contentItem: AppIcon { name: "trash"; size: 20; color: Theme.textMuted }
            background: Rectangle {
                radius: Theme.touchTarget / 2
                color: parent.down ? Theme.surfaceMuted : "transparent"
            }
        }
    }
}

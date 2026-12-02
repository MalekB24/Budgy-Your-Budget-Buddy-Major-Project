// Category budgets for one month, with progress and alerts.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Item {
    id: page
    property bool wide: false
    signal newBudgetRequested()
    signal editBudgetRequested(string category, string limitInput)
    signal deleteBudgetRequested(string category)

    PageScroll {
        anchors.fill: parent

        PageHeader {
            title: "Budgets"
            subtitle: "Monthly limits repeat every month"
            PrimaryButton {
                text: "New"
                iconName: "plus"
                implicitHeight: Theme.touchTarget
                onClicked: page.newBudgetRequested()
            }
        }

        // Month picker: browse spending in earlier or later months.
        Card {
            padding: 6
            RowLayout {
                Layout.fillWidth: true
                ToolButton {
                    implicitWidth: Theme.touchTarget; implicitHeight: Theme.touchTarget
                    Accessible.name: "Previous month"
                    onClicked: budgy.showPreviousBudgetMonth()
                    contentItem: AppIcon { name: "left"; color: Theme.text }
                    background: Rectangle { radius: 24; color: parent.down ? Theme.surfaceMuted : "transparent" }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: budgy.budgetMonthLabel
                        font.pixelSize: 18
                        font.weight: Font.Bold
                        color: Theme.text
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: budgy.alertCount > 0
                              ? budgy.alertCount + (budgy.alertCount === 1 ? " budget needs attention" : " budgets need attention")
                              : "All budgets within limits"
                        font.pixelSize: Theme.fontSmall
                        color: budgy.alertCount > 0 ? Theme.expense : Theme.textMuted
                    }
                }
                ToolButton {
                    implicitWidth: Theme.touchTarget; implicitHeight: Theme.touchTarget
                    Accessible.name: "Next month"
                    onClicked: budgy.showNextBudgetMonth()
                    contentItem: AppIcon { name: "right"; color: Theme.text }
                    background: Rectangle { radius: 24; color: parent.down ? Theme.surfaceMuted : "transparent" }
                }
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: page.wide ? 2 : 1
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing

            Repeater {
                model: budgy.budgets
                delegate: BudgetCard {
                    required property var modelData
                    budget: modelData
                    showActions: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    onEditRequested: (category, limitInput) => page.editBudgetRequested(category, limitInput)
                    onDeleteRequested: category => page.deleteBudgetRequested(category)
                }
            }
        }

        Card {
            visible: budgy.budgets.length === 0
            spacing: 14
            AppIcon { name: "wallet"; size: 36; color: Theme.primary }
            Text {
                text: "No budgets yet"
                font.pixelSize: 18
                font.weight: Font.Bold
                color: Theme.text
            }
            Text {
                text: "Pick a category and a monthly limit. Budgy adds up that month's expenses and warns you when you reach the limit."
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.fontBody - 1
                Layout.fillWidth: true
            }
            PrimaryButton {
                text: "Create a budget"
                iconName: "plus"
                onClicked: page.newBudgetRequested()
            }
        }
    }
}

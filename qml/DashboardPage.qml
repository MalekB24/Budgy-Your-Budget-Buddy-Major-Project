// Home screen: balance, this month's totals, budgets, and recent activity.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Item {
    id: page
    property bool wide: false
    signal addRequested(bool isIncome)
    signal newBudgetRequested()
    signal showTab(int tab)

    PageScroll {
        anchors.fill: parent

        PageHeader {
            title: "Budgy"
            subtitle: "Your budget buddy · " + budgy.currentMonthLabel
        }

        // Balance card
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: balanceColumn.implicitHeight + 44
            radius: Theme.radius + 4
            gradient: Gradient {
                GradientStop { position: 0; color: Theme.primary }
                GradientStop { position: 1; color: Theme.primaryDark }
            }

            ColumnLayout {
                id: balanceColumn
                anchors.fill: parent
                anchors.margins: 22
                spacing: 6

                Text {
                    text: "Current balance"
                    color: "#CFE9E2"
                    font.pixelSize: Theme.fontBody - 1
                    font.weight: Font.Medium
                }
                Text {
                    text: budgy.balanceText
                    color: "white"
                    font.pixelSize: Theme.fontHuge + (page.wide ? 6 : 0)
                    font.weight: Font.Bold
                    Accessible.name: "Current balance " + budgy.balanceText
                }
                Text {
                    text: "Starting balance " + budgy.startingBalanceText + "  ·  " +
                          budgy.transactionCount + (budgy.transactionCount === 1 ? " transaction" : " transactions")
                    color: "#CFE9E2"
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }
        }

        // This month's income and expenses
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Repeater {
                model: [
                    { label: "Income", value: budgy.monthIncomeText, icon: "income", isIncome: true },
                    { label: "Expenses", value: budgy.monthExpenseText, icon: "expense", isIncome: false }
                ]
                delegate: Card {
                    required property var modelData
                    padding: 16
                    spacing: 6
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            implicitWidth: 30; implicitHeight: 30; radius: 15
                            color: modelData.isIncome ? Theme.incomeSoft : Theme.expenseSoft
                            AppIcon {
                                anchors.centerIn: parent
                                name: modelData.icon
                                size: 16
                                color: modelData.isIncome ? Theme.income : Theme.expense
                            }
                        }
                        Text {
                            text: modelData.label
                            font.pixelSize: Theme.fontSmall + 1
                            color: Theme.textMuted
                        }
                    }
                    Text {
                        text: modelData.value
                        font.pixelSize: 21
                        font.weight: Font.Bold
                        color: Theme.text
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }
                    Text {
                        text: "This month"
                        font.pixelSize: 12
                        color: Theme.textMuted
                    }
                }
            }
        }

        // Quick actions
        GridLayout {
            Layout.fillWidth: true
            columns: page.width < 380 ? 1 : 3
            columnSpacing: 10
            rowSpacing: 10
            PrimaryButton { text: "Expense"; iconName: "expense"; Layout.fillWidth: true; onClicked: page.addRequested(false) }
            PrimaryButton { text: "Income"; iconName: "income"; style: "outline"; Layout.fillWidth: true; onClicked: page.addRequested(true) }
            PrimaryButton { text: "Budget"; iconName: "wallet"; style: "outline"; Layout.fillWidth: true; onClicked: page.newBudgetRequested() }
        }

        // On wide windows, budgets and recent transactions sit side by side.
        GridLayout {
            Layout.fillWidth: true
            columns: page.wide ? 2 : 1
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: 1
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "Budgets this month"; font.pixelSize: 18; font.weight: Font.Bold; color: Theme.text; Layout.fillWidth: true }
                    Button {
                        text: "See all"
                        flat: true
                        font.pixelSize: Theme.fontSmall + 1
                        implicitHeight: 40
                        onClicked: page.showTab(2)
                        contentItem: Text { text: parent.text; font: parent.font; color: Theme.primary }
                        background: Item { }
                    }
                }

                Repeater {
                    model: budgy.currentMonthBudgets
                    delegate: BudgetCard {
                        required property var modelData
                        required property int index
                        visible: index < 4
                        budget: modelData
                        compact: true
                    }
                }

                Card {
                    visible: budgy.currentMonthBudgets.length === 0
                    Text {
                        text: "No budgets yet. Set a monthly limit for a category, like Food, and Budgy will warn you when you reach it."
                        wrapMode: Text.WordWrap
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall + 1
                        Layout.fillWidth: true
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: 1
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "Recent activity"; font.pixelSize: 18; font.weight: Font.Bold; color: Theme.text; Layout.fillWidth: true }
                    Button {
                        text: "See all"
                        flat: true
                        font.pixelSize: Theme.fontSmall + 1
                        implicitHeight: 40
                        onClicked: page.showTab(1)
                        contentItem: Text { text: parent.text; font: parent.font; color: Theme.primary }
                        background: Item { }
                    }
                }

                Card {
                    padding: 8
                    spacing: 0
                    Repeater {
                        model: budgy.recentTransactions
                        delegate: TransactionRow {
                            required property var modelData
                            item: modelData
                            Layout.leftMargin: 8
                            Layout.rightMargin: 8
                        }
                    }
                    Text {
                        visible: budgy.transactionCount === 0
                        text: "No transactions yet. Tap Expense or Income to add your first one."
                        wrapMode: Text.WordWrap
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontSmall + 1
                        Layout.fillWidth: true
                        Layout.margins: 10
                    }
                }
            }
        }
    }
}

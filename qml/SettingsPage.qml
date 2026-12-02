// Starting balance, local data information, and reset.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Item {
    id: page
    property string balanceError: ""
    signal resetRequested()
    signal notify(string message)

    PageScroll {
        anchors.fill: parent

        PageHeader { title: "Settings" }

        Card {
            Text { text: "Starting balance"; font.pixelSize: 18; font.weight: Font.Bold; color: Theme.text }
            Text {
                text: "Your current balance is always calculated as the starting balance plus income minus expenses."
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall + 1
                Layout.fillWidth: true
            }
            FormField {
                id: balanceField
                label: "Amount"
                prefix: "$"
                text: budgy.startingBalanceInput
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                onAccepted: saveBalance.clicked()
            }
            Text {
                visible: page.balanceError.length > 0
                text: page.balanceError
                color: Theme.expense
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                font.pixelSize: Theme.fontSmall + 1
            }
            PrimaryButton {
                id: saveBalance
                text: "Update starting balance"
                iconName: "check"
                Layout.fillWidth: true
                onClicked: {
                    page.balanceError = budgy.setStartingBalance(balanceField.text)
                    if (page.balanceError === "")
                        page.notify("Starting balance updated")
                }
            }
        }

        Card {
            RowLayout {
                spacing: 8
                AppIcon { name: "lock"; size: 20; color: Theme.primary }
                Text { text: "Your data"; font.pixelSize: 18; font.weight: Font.Bold; color: Theme.text }
            }
            Text {
                text: "Budgy saves automatically after every change. Data stays on this device only: no bank connections, no accounts, no cloud."
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall + 1
                Layout.fillWidth: true
            }
            Text {
                text: "Saved at"
                font.pixelSize: Theme.fontSmall
                font.weight: Font.DemiBold
                color: Theme.text
            }
            Text {
                text: budgy.dataFilePath
                wrapMode: Text.WrapAnywhere
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall
                font.family: "monospace"
                Layout.fillWidth: true
            }
        }

        Card {
            border.color: Theme.expenseSoft
            Text { text: "Reset all data"; font.pixelSize: 18; font.weight: Font.Bold; color: Theme.text }
            Text {
                text: "Deletes your starting balance, every transaction, and every budget. This cannot be undone."
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall + 1
                Layout.fillWidth: true
            }
            PrimaryButton {
                text: "Reset all data…"
                iconName: "trash"
                style: "danger"
                Layout.fillWidth: true
                onClicked: page.resetRequested()
            }
        }

        Card {
            RowLayout {
                spacing: 8
                AppIcon { name: "chart"; size: 20; color: Theme.textMuted }
                Text { text: "Coming later: six-month projection"; font.pixelSize: Theme.fontBody; font.weight: Font.Bold; color: Theme.text }
            }
            Text {
                text: "A future version will estimate the next six months from your past transactions. It will be an estimate only, not a guarantee."
                wrapMode: Text.WordWrap
                color: Theme.textMuted
                font.pixelSize: Theme.fontSmall + 1
                Layout.fillWidth: true
            }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "Budgy 1.0 · CIS 25 project"
            color: Theme.textMuted
            font.pixelSize: Theme.fontSmall
        }
    }
}

// First-launch screen: asks for the starting balance once.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Rectangle {
    id: page
    color: Theme.background
    property string errorText: ""

    function finish() {
        errorText = budgy.completeSetup(balanceField.text)
    }

    PageScroll {
        anchors.fill: parent
        bottomPadding: 24

        Item { implicitHeight: Math.max(24, (page.height - 640) / 2) }

        // Simple logo: rounded square with a wallet icon.
        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 84
            implicitHeight: 84
            radius: 26
            color: Theme.primary
            AppIcon { anchors.centerIn: parent; name: "wallet"; size: 42; color: "white"; strokeWidth: 2.2 }
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: "Welcome to Budgy"
            font.pixelSize: 30
            font.weight: Font.Bold
            color: Theme.text
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            Layout.fillWidth: true
            Layout.maximumWidth: 420
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: "Your budget buddy. Let's start with how much money you have right now."
            font.pixelSize: Theme.fontBody
            color: Theme.textMuted
        }

        Card {
            Layout.maximumWidth: 460
            Layout.alignment: Qt.AlignHCenter
            spacing: 14

            FormField {
                id: balanceField
                label: "Starting balance"
                prefix: "$"
                large: true
                placeholderText: "0.00"
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                helperText: "Use the total in your account today. You can change it later in Settings."
                onAccepted: page.finish()
            }

            Text {
                visible: page.errorText.length > 0
                text: page.errorText
                color: Theme.expense
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
                font.pixelSize: Theme.fontSmall + 1
            }

            PrimaryButton {
                text: "Start budgeting"
                iconName: "check"
                Layout.fillWidth: true
                onClicked: page.finish()
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            AppIcon { name: "lock"; size: 16; color: Theme.textMuted }
            Text {
                Layout.maximumWidth: page.width - 64
                wrapMode: Text.WordWrap
                text: "Everything stays on this device. No bank login, no account."
                font.pixelSize: Theme.fontSmall
                color: Theme.textMuted
            }
        }
    }
}

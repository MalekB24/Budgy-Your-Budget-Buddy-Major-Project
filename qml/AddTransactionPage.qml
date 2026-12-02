// Form for recording an income or expense.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Rectangle {
    id: page
    property bool isIncome: false
    property string errorText: ""
    signal done(string message)

    color: Theme.background

    function save() {
        // All checks happen in C++; an empty result means it was saved.
        errorText = budgy.addTransaction(isIncome, amountField.text, descriptionField.text,
                                         categoryField.text, dateField.text)
        if (errorText === "")
            done(isIncome ? "Income saved" : "Expense saved")
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top bar with a close button
        RowLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.contentMaxWidth
            Layout.alignment: Qt.AlignHCenter
            Layout.margins: 8
            ToolButton {
                implicitWidth: Theme.touchTarget
                implicitHeight: Theme.touchTarget
                Accessible.name: "Cancel"
                onClicked: page.done("")
                contentItem: AppIcon { name: "close"; color: Theme.text }
                background: Rectangle { radius: 24; color: parent.down ? Theme.surfaceMuted : "transparent" }
            }
            Text {
                text: page.isIncome ? "Add income" : "Add expense"
                font.pixelSize: Theme.fontTitle
                font.weight: Font.Bold
                color: Theme.text
                Layout.fillWidth: true
            }
        }

        PageScroll {
            Layout.fillWidth: true
            Layout.fillHeight: true
            bottomPadding: 24

            // Expense / Income selector
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 56
                radius: Theme.smallRadius
                color: Theme.surfaceMuted

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 4
                    Repeater {
                        model: [ { income: false, label: "Expense", icon: "expense" },
                                 { income: true, label: "Income", icon: "income" } ]
                        delegate: AbstractButton {
                            required property var modelData
                            readonly property bool selected: page.isIncome === modelData.income
                            readonly property color accent: modelData.income ? Theme.income : Theme.expense
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Accessible.name: modelData.label
                            Accessible.checked: selected
                            onClicked: page.isIncome = modelData.income
                            background: Rectangle {
                                radius: Theme.smallRadius - 3
                                color: parent.selected ? Theme.surface : "transparent"
                                border.width: parent.selected ? 2 : 0
                                border.color: parent.accent
                            }
                            contentItem: RowLayout {
                                spacing: 8
                                Item { Layout.fillWidth: true }
                                AppIcon { name: modelData.icon; size: 20; color: parent.parent.selected ? parent.parent.accent : Theme.textMuted }
                                Text {
                                    text: modelData.label
                                    font.pixelSize: Theme.fontBody
                                    font.weight: Font.Bold
                                    color: parent.parent.selected ? parent.parent.accent : Theme.textMuted
                                }
                                Item { Layout.fillWidth: true }
                            }
                        }
                    }
                }
            }

            Card {
                spacing: 16

                FormField {
                    id: amountField
                    label: "Amount"
                    prefix: "$"
                    large: true
                    placeholderText: "0.00"
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    Component.onCompleted: input.forceActiveFocus()
                }

                FormField {
                    id: descriptionField
                    label: "Description"
                    placeholderText: page.isIncome ? "e.g. Paycheck" : "e.g. Lunch with friends"
                }

                FormField {
                    id: categoryField
                    label: "Category"
                    placeholderText: "Pick one below or type your own"
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: budgy.categories
                        delegate: Button {
                            required property string modelData
                            readonly property bool selected: categoryField.text === modelData
                            text: modelData
                            implicitHeight: 40
                            font.pixelSize: Theme.fontSmall + 1
                            Accessible.name: "Category " + modelData
                            onClicked: categoryField.text = modelData
                            contentItem: Text {
                                text: parent.text
                                font: parent.font
                                color: parent.selected ? Theme.primaryDark : Theme.text
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            background: Rectangle {
                                radius: 20
                                color: parent.selected ? Theme.primarySoft : Theme.surfaceMuted
                                border.width: parent.selected ? 1.5 : 0
                                border.color: Theme.primary
                            }
                        }
                    }
                }

                FormField {
                    id: dateField
                    label: "Date (YYYY-MM-DD)"
                    text: budgy.todayDate()
                    inputMethodHints: Qt.ImhDate
                }

                RowLayout {
                    spacing: 8
                    PrimaryButton {
                        text: "Today"; style: "outline"; implicitHeight: 40
                        onClicked: dateField.text = budgy.todayDate()
                    }
                    PrimaryButton {
                        text: "Yesterday"; style: "outline"; implicitHeight: 40
                        onClicked: dateField.text = budgy.shiftDate(budgy.todayDate(), -1)
                    }
                }
            }

            // Validation message from C++
            Rectangle {
                visible: page.errorText.length > 0
                Layout.fillWidth: true
                implicitHeight: errorLabel.implicitHeight + 24
                radius: Theme.smallRadius
                color: Theme.expenseSoft
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    AppIcon { name: "alert"; size: 18; color: Theme.expense; Layout.alignment: Qt.AlignTop }
                    Text {
                        id: errorLabel
                        text: page.errorText
                        wrapMode: Text.WordWrap
                        color: Theme.text
                        font.pixelSize: Theme.fontSmall + 1
                        Layout.fillWidth: true
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                PrimaryButton {
                    text: "Cancel"
                    style: "outline"
                    Layout.fillWidth: true
                    onClicked: page.done("")
                }
                PrimaryButton {
                    text: page.isIncome ? "Save income" : "Save expense"
                    iconName: "check"
                    Layout.fillWidth: true
                    onClicked: page.save()
                }
            }
        }
    }
}

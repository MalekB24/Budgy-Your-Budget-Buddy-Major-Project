// Pop-up form for creating or editing a category's monthly limit.
// Editing an existing category updates its one budget (BudgetManager::addBudget).
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Dialog {
    id: dialog
    property bool editing: false
    property string errorText: ""
    signal saved(string category)

    function openForNew() {
        editing = false
        categoryField.text = ""
        limitField.text = ""
        errorText = ""
        open()
    }
    function openForEdit(category, limitInput) {
        editing = true
        categoryField.text = category
        limitField.text = limitInput
        errorText = ""
        open()
    }

    modal: true
    anchors.centerIn: parent
    width: Math.min(parent ? parent.width - 32 : 400, 460)
    padding: 20
    title: editing ? "Edit monthly limit" : "New monthly budget"

    background: Rectangle { radius: Theme.radius; color: Theme.surface }
    header: Text {
        text: dialog.title
        font.pixelSize: Theme.fontTitle
        font.weight: Font.Bold
        color: Theme.text
        padding: 20
        bottomPadding: 0
    }

    contentItem: ColumnLayout {
        spacing: 14

        FormField {
            id: categoryField
            label: "Category"
            placeholderText: "e.g. Food"
            readOnly: dialog.editing
        }

        // Tap a suggestion instead of typing.
        Flow {
            visible: !dialog.editing
            Layout.fillWidth: true
            spacing: 8
            Repeater {
                model: budgy.categories
                delegate: Button {
                    required property string modelData
                    text: modelData
                    implicitHeight: 36
                    font.pixelSize: Theme.fontSmall
                    onClicked: categoryField.text = modelData
                    background: Rectangle {
                        radius: 18
                        color: categoryField.text === parent.text ? Theme.primarySoft : Theme.surfaceMuted
                        border.color: categoryField.text === parent.text ? Theme.primary : "transparent"
                    }
                }
            }
        }

        FormField {
            id: limitField
            label: "Monthly limit"
            prefix: "$"
            placeholderText: "0.00"
            inputMethodHints: Qt.ImhFormattedNumbersOnly
            helperText: "Repeats every month. Spending resets on the 1st."
            onAccepted: saveButton.clicked()
        }

        Text {
            visible: dialog.errorText.length > 0
            text: dialog.errorText
            color: Theme.expense
            wrapMode: Text.WordWrap
            font.pixelSize: Theme.fontSmall + 1
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            PrimaryButton {
                text: "Cancel"
                style: "outline"
                Layout.fillWidth: true
                onClicked: dialog.close()
            }
            PrimaryButton {
                id: saveButton
                text: "Save"
                iconName: "check"
                Layout.fillWidth: true
                onClicked: {
                    // The controller validates and returns "" on success.
                    dialog.errorText = budgy.setBudget(categoryField.text, limitField.text)
                    if (dialog.errorText === "") {
                        dialog.saved(categoryField.text)
                        dialog.close()
                    }
                }
            }
        }
    }
}

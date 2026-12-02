// Main window: navigation, screens, and pop-up messages.
//
// QML basics used in this project:
//  - Each "Type { ... }" block creates an object, such as a Text or Rectangle.
//  - "property" declares a value; when something it depends on changes,
//    QML updates it automatically (this is called a "binding").
//  - "budgy" is the C++ BudgyController (see src/app/main.cpp).
//  - "signal" + "onSomething:" handlers let screens tell Main what to do.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

ApplicationWindow {
    id: window
    width: 420
    height: 860
    minimumWidth: 340
    minimumHeight: 560
    visible: true
    title: "Budgy – Your Budget Buddy"
    color: Theme.background
    font.pixelSize: Theme.fontBody

    // Wide windows (desktop) use a side rail instead of a bottom bar.
    readonly property bool wide: width >= Theme.wideBreakpoint
    property int currentTab: 0

    readonly property var tabs: [
        { label: "Home", icon: "home" },
        { label: "Activity", icon: "list" },
        { label: "Budgets", icon: "wallet" },
        { label: "Settings", icon: "settings" }
    ]

    function openAddTransaction(isIncome) {
        stack.push(addPageComponent, { isIncome: isIncome })
    }

    function showToast(message) {
        toastText.text = message
        toast.opacity = 1
        toastTimer.restart()
    }

    function confirm(title, message, actionLabel, action) {
        confirmDialog.title = title
        confirmDialog.message = message
        confirmDialog.actionLabel = actionLabel
        confirmDialog.action = action
        confirmDialog.open()
    }

    // React to signals sent by the C++ controller.
    Connections {
        target: budgy
        function onBudgetAlert(title, message) {
            alertDialog.title = title
            alertDialog.message = message
            alertDialog.open()
        }
        function onStorageError(message) {
            errorDialog.message = message
            errorDialog.open()
        }
        function onDataChanged() {
            if (!budgy.isSetUp) {
                stack.pop(null)
                window.currentTab = 0
            }
        }
    }

    Component.onCompleted: {
        if (budgy.startupError.length > 0) {
            errorDialog.message = budgy.startupError
            errorDialog.open()
        }
    }

    // ----- First launch -----
    SetupPage {
        anchors.fill: parent
        visible: !budgy.isSetUp
    }

    // ----- Main app. StackView lets the Add screen slide over the tabs. -----
    StackView {
        id: stack
        anchors.fill: parent
        visible: budgy.isSetUp
        initialItem: shell
    }

    Component {
        id: addPageComponent
        AddTransactionPage {
            onDone: message => {
                stack.pop()
                if (message.length > 0)
                    window.showToast(message)
            }
        }
    }

    Item {
        id: shell

        RowLayout {
            anchors.fill: parent
            spacing: 0

            // Side rail (desktop only)
            Rectangle {
                visible: window.wide
                Layout.fillHeight: true
                implicitWidth: 104
                color: Theme.surface
                Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.border }

                ColumnLayout {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 20
                    spacing: 10

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: 52; implicitHeight: 52; radius: 16
                        color: Theme.primary
                        AppIcon { anchors.centerIn: parent; name: "wallet"; size: 26; color: "white" }
                    }
                    PrimaryButton {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 8
                        Layout.bottomMargin: 8
                        implicitWidth: 56
                        implicitHeight: 56
                        iconName: "plus"
                        Accessible.name: "Add transaction"
                        onClicked: window.openAddTransaction(false)
                    }
                    Repeater {
                        model: window.tabs
                        delegate: NavButton {
                            required property var modelData
                            required property int index
                            text: modelData.label
                            iconName: modelData.icon
                            selected: window.currentTab === index
                            badgeCount: index === 2 ? budgy.currentMonthAlertCount : 0
                            onClicked: window.currentTab = index
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // StackLayout shows only one screen at a time.
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: window.currentTab

                    DashboardPage {
                        wide: window.wide
                        onAddRequested: isIncome => window.openAddTransaction(isIncome)
                        onNewBudgetRequested: budgetDialog.openForNew()
                        onShowTab: tab => window.currentTab = tab
                    }
                    TransactionsPage {
                        onAddRequested: isIncome => window.openAddTransaction(isIncome)
                        onDeleteRequested: (index, description) => window.confirm(
                            "Delete transaction?",
                            "\"" + description + "\" will be removed and your balance recalculated.",
                            "Delete",
                            function() { budgy.removeTransaction(index); window.showToast("Transaction deleted") })
                    }
                    BudgetsPage {
                        wide: window.wide
                        onNewBudgetRequested: budgetDialog.openForNew()
                        onEditBudgetRequested: (category, limitInput) => budgetDialog.openForEdit(category, limitInput)
                        onDeleteBudgetRequested: category => window.confirm(
                            "Remove " + category + " budget?",
                            "The monthly limit is removed. Your transactions are kept.",
                            "Remove",
                            function() { budgy.removeBudget(category); window.showToast("Budget removed") })
                    }
                    SettingsPage {
                        onNotify: message => window.showToast(message)
                        onResetRequested: window.confirm(
                            "Reset all data?",
                            "This permanently deletes your starting balance, all " + budgy.transactionCount +
                            " transactions, and all budgets from this device. This cannot be undone.",
                            "Delete everything",
                            function() { budgy.resetAllData() })
                    }
                }

                // Bottom navigation bar (phones and narrow windows)
                Rectangle {
                    visible: !window.wide
                    Layout.fillWidth: true
                    implicitHeight: 76
                    color: Theme.surface
                    Rectangle { width: parent.width; height: 1; color: Theme.border }

                    RowLayout {
                        anchors.fill: parent
                        anchors.topMargin: 6
                        anchors.bottomMargin: 6
                        spacing: 0
                        Repeater {
                            model: window.tabs
                            delegate: NavButton {
                                required property var modelData
                                required property int index
                                Layout.fillWidth: true
                                text: modelData.label
                                iconName: modelData.icon
                                selected: window.currentTab === index
                                badgeCount: index === 2 ? budgy.currentMonthAlertCount : 0
                                onClicked: window.currentTab = index
                            }
                        }
                    }
                }
            }
        }

        // Floating add button on phone screens (not on Settings)
        PrimaryButton {
            visible: !window.wide && window.currentTab < 3
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: 20
            anchors.bottomMargin: 76 + 18
            implicitWidth: 60
            implicitHeight: 60
            iconName: "plus"
            Accessible.name: "Add transaction"
            onClicked: window.openAddTransaction(false)
            background: Rectangle {
                radius: 20
                color: parent.down ? Theme.primaryDark : Theme.primary
            }
        }
    }

    // ----- Pop-ups -----
    BudgetDialog {
        id: budgetDialog
        parent: window.contentItem
        onSaved: category => window.showToast(category + " budget saved")
    }

    // Reusable message box (used for alerts, errors, and confirmations).
    component MessageDialog: Dialog {
        id: box
        property string message
        property string iconName: "info"
        property color accent: Theme.primary
        default property alias buttons: buttonRow.data

        modal: true
        parent: window.contentItem
        anchors.centerIn: parent
        width: Math.min(window.width - 32, 440)
        padding: 22
        background: Rectangle { radius: Theme.radius; color: Theme.surface }
        header: Item { }  // the title is drawn below, next to the icon

        contentItem: ColumnLayout {
            spacing: 14
            RowLayout {
                spacing: 10
                Rectangle {
                    implicitWidth: 40; implicitHeight: 40; radius: 20
                    color: Qt.rgba(box.accent.r, box.accent.g, box.accent.b, 0.12)
                    AppIcon { anchors.centerIn: parent; name: box.iconName; size: 22; color: box.accent }
                }
                Text {
                    text: box.title
                    font.pixelSize: 19
                    font.weight: Font.Bold
                    color: Theme.text
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
            }
            Text {
                text: box.message
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontBody
                color: Theme.text
                lineHeight: 1.15
                Layout.fillWidth: true
            }
            RowLayout {
                id: buttonRow
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: 10
            }
        }
    }

    MessageDialog {
        id: alertDialog
        iconName: "alert"
        accent: Theme.expense
        PrimaryButton { text: "View budgets"; style: "outline"; Layout.fillWidth: true
            onClicked: { alertDialog.close(); window.currentTab = 2 } }
        PrimaryButton { text: "OK"; Layout.fillWidth: true; onClicked: alertDialog.close() }
    }

    MessageDialog {
        id: errorDialog
        title: "Something went wrong"
        iconName: "alert"
        accent: Theme.warning
        PrimaryButton { text: "OK"; Layout.fillWidth: true
            onClicked: { errorDialog.close(); budgy.clearStartupError() } }
    }

    MessageDialog {
        id: confirmDialog
        property string actionLabel: "OK"
        property var action: null
        iconName: "alert"
        accent: Theme.expense
        PrimaryButton { text: "Cancel"; style: "outline"; Layout.fillWidth: true; onClicked: confirmDialog.close() }
        PrimaryButton {
            text: confirmDialog.actionLabel
            style: "danger"
            Layout.fillWidth: true
            onClicked: {
                confirmDialog.close()
                if (confirmDialog.action)
                    confirmDialog.action()
            }
        }
    }

    // Small message that appears for a moment at the bottom.
    Rectangle {
        id: toast
        opacity: 0
        visible: opacity > 0
        z: 100
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: window.wide ? 32 : 170
        width: toastText.implicitWidth + 40
        height: 44
        radius: 22
        color: Theme.text
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Text {
            id: toastText
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: Theme.fontBody - 1
            font.weight: Font.Medium
        }
        Timer { id: toastTimer; interval: 2200; onTriggered: toast.opacity = 0 }
    }
}

// Lists every transaction, newest first, grouped by month.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import Budgy

Item {
    id: page
    signal addRequested(bool isIncome)
    signal deleteRequested(int index, string description)

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        ColumnLayout {
            Layout.fillWidth: true
            Layout.maximumWidth: Theme.contentMaxWidth
            Layout.alignment: Qt.AlignHCenter
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            spacing: 8

            PageHeader {
                title: "Transactions"
                subtitle: budgy.transactionCount + (budgy.transactionCount === 1 ? " entry" : " entries")
                PrimaryButton {
                    text: "Add"
                    iconName: "plus"
                    implicitHeight: Theme.touchTarget
                    onClicked: page.addRequested(false)
                }
            }

            // Filter: All / Income / Expenses (a "segmented control").
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 48
                radius: Theme.smallRadius
                color: Theme.surfaceMuted

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 4
                    Repeater {
                        model: [
                            { key: "all", label: "All" },
                            { key: "income", label: "Income" },
                            { key: "expense", label: "Expenses" }
                        ]
                        delegate: AbstractButton {
                            required property var modelData
                            readonly property bool selected: budgy.transactionFilter === modelData.key
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Accessible.name: "Show " + modelData.label
                            onClicked: budgy.transactionFilter = modelData.key
                            background: Rectangle {
                                radius: Theme.smallRadius - 3
                                color: parent.selected ? Theme.surface : "transparent"
                                border.color: parent.selected ? Theme.border : "transparent"
                            }
                            contentItem: Text {
                                text: parent.modelData.label
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.pixelSize: Theme.fontBody - 1
                                font.weight: parent.selected ? Font.Bold : Font.Medium
                                color: parent.selected ? Theme.text : Theme.textMuted
                            }
                        }
                    }
                }
            }
            Item { implicitHeight: 4 }
        }

        // ListView only creates rows that are on screen, so long lists stay fast.
        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: budgy.transactions
            bottomMargin: 96
            ScrollBar.vertical: ScrollBar { }

            // "section" adds a month heading whenever monthLabel changes.
            section.property: "monthLabel"
            section.delegate: Item {
                required property string section
                width: list.width
                height: 44
                Text {
                    x: Math.max(16, (list.width - Theme.contentMaxWidth) / 2)
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 6
                    text: parent.section
                    font.pixelSize: Theme.fontSmall + 1
                    font.weight: Font.Bold
                    color: Theme.textMuted
                }
            }

            delegate: Item {
                required property var modelData
                width: list.width
                height: 76
                Rectangle {
                    width: Math.min(list.width - 32, Theme.contentMaxWidth)
                    x: (list.width - width) / 2
                    height: 72
                    radius: Theme.smallRadius
                    color: Theme.surface
                    border.color: Theme.border
                    TransactionRow {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 4
                        item: modelData
                        showDelete: true
                        onDeleteRequested: (index, description) => page.deleteRequested(index, description)
                    }
                }
            }

            // Shown when the list is empty.
            Text {
                visible: list.count === 0
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 360)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: budgy.transactionCount === 0
                      ? "No transactions yet.\nTap Add to record your first income or expense."
                      : "Nothing matches this filter."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBody
            }
        }
    }
}

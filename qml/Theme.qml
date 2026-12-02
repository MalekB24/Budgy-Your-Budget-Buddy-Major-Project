// Theme.qml holds the colours, sizes, and spacing shared by every screen.
// "pragma Singleton" means there is only one Theme object, and any QML
// file can read it directly, for example `color: Theme.primary`.
pragma Singleton
import QtQuick

QtObject {
    // Colours (chosen for good contrast on a light background)
    readonly property color background: "#F3F5F2"
    readonly property color surface: "#FFFFFF"
    readonly property color surfaceMuted: "#EEF2EE"
    readonly property color border: "#DDE3DD"
    readonly property color text: "#17211D"
    readonly property color textMuted: "#56635D"
    readonly property color primary: "#0E6B5C"
    readonly property color primaryDark: "#0A4F44"
    readonly property color primarySoft: "#DCEFEA"
    readonly property color textOnPrimary: "#FFFFFF"
    readonly property color income: "#157A3B"
    readonly property color incomeSoft: "#DFF3E5"
    readonly property color expense: "#B3261E"
    readonly property color expenseSoft: "#FBE4E1"
    readonly property color warning: "#9A5B00"
    readonly property color warningSoft: "#FDF0D5"

    // Sizes
    readonly property int radius: 18
    readonly property int smallRadius: 12
    readonly property int spacing: 16
    readonly property int touchTarget: 48     // minimum height for tappable things
    readonly property int contentMaxWidth: 760
    readonly property int wideBreakpoint: 840 // wider windows get a side rail

    // Text sizes
    readonly property int fontSmall: 13
    readonly property int fontBody: 16
    readonly property int fontTitle: 22
    readonly property int fontHuge: 38

    // Budget status helpers. Every status has a colour AND an icon AND a
    // label, so it is readable without relying on colour alone.
    function statusColor(status) {
        if (status === "exceeded") return expense
        if (status === "reached") return expense
        if (status === "near") return warning
        return income
    }
    function statusSoftColor(status) {
        if (status === "exceeded" || status === "reached") return expenseSoft
        if (status === "near") return warningSoft
        return incomeSoft
    }
    function statusIcon(status) {
        if (status === "exceeded" || status === "reached") return "alert"
        if (status === "near") return "info"
        return "check"
    }
}

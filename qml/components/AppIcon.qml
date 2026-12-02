// A small line icon drawn with QtQuick.Shapes, so it can take any colour.
// Each icon is an SVG path on a 24 x 24 grid.
import QtQuick
import QtQuick.Shapes

Item {
    id: root
    property string name: "home"
    property color color: "black"
    property real size: 24
    property real strokeWidth: 2

    width: size
    height: size

    readonly property var paths: ({
        "home": "M3 10.5 L12 3 L21 10.5 V21 H15 V14 H9 V21 H3 Z",
        "list": "M8 6 H21 M8 12 H21 M8 18 H21 M3.5 6 H4 M3.5 12 H4 M3.5 18 H4",
        "wallet": "M3 7 H20 V20 H3 Z M3 7 L16 3 V7 M16 13.5 H17",
        "settings": "M4 21 V14 M4 10 V3 M12 21 V12 M12 8 V3 M20 21 V16 M20 12 V3 M1 14 H7 M9 8 H15 M17 16 H23",
        "plus": "M12 5 V19 M5 12 H19",
        "income": "M17 7 L7 17 M17 17 H7 V7",
        "expense": "M7 17 L17 7 M7 7 H17 V17",
        "alert": "M12 3 L22 20 H2 Z M12 9.5 V13.5 M12 17 V17.2",
        "info": "M12 2 A10 10 0 1 0 12 22 A10 10 0 1 0 12 2 Z M12 11 V16.5 M12 7.5 V7.7",
        "check": "M20 6 L9 17 L4 12",
        "left": "M15 18 L9 12 L15 6",
        "right": "M9 18 L15 12 L9 6",
        "close": "M18 6 L6 18 M6 6 L18 18",
        "trash": "M3 6 H21 M8 6 V3.5 H16 V6 M19 6 L18 21 H6 L5 6 M10 10.5 V16.5 M14 10.5 V16.5",
        "edit": "M16 3.5 L20.5 8 L8 20.5 H3.5 V16 Z M13.5 6 L18 10.5",
        "calendar": "M4 5 H20 V21 H4 Z M4 10 H20 M8 3 V7 M16 3 V7",
        "lock": "M5 11 H19 V21 H5 Z M8 11 V7.5 A4 4 0 0 1 16 7.5 V11",
        "chart": "M3 3 V21 H21 M7 15 L11 11 L14 14 L20 8"
    })

    // Draw on a 24 x 24 grid, then scale. The layer with samples gives smooth edges.
    layer.enabled: true
    layer.samples: 4
    layer.smooth: true

    Shape {
        width: 24
        height: 24
        scale: root.size / 24
        transformOrigin: Item.TopLeft

        ShapePath {
            strokeColor: root.color
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: root.paths[root.name] || "" }
        }
    }
}

import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

// A pane of glass: a light diagonal sheen, a bright upper edge, a dark lower edge and a soft shadow.
Item {
    id: root

    property color base: Theme.panel        // what is behind the glass; keeps the shadow from showing through
    property color sheenStart: Theme.glassStart
    property color sheenEnd: Theme.glassEnd
    property color edge: Theme.glassEdge
    property real highlight: 0.16           // brightness of the upper edge
    property color lowerEdge: "#2e000000"
    property color shadow: "#50000000"
    property real shadowSize: 8
    property real radius: 8
    property int fadeTime: 180

    Behavior on sheenStart { ColorAnimation { duration: root.fadeTime } }
    Behavior on sheenEnd { ColorAnimation { duration: root.fadeTime } }
    Behavior on edge { ColorAnimation { duration: root.fadeTime } }
    Behavior on highlight { NumberAnimation { duration: root.fadeTime } }
    Behavior on lowerEdge { ColorAnimation { duration: root.fadeTime } }
    Behavior on shadow { ColorAnimation { duration: root.fadeTime } }

    RectangularShadow {
        anchors.fill: parent
        radius: root.radius
        offset.y: root.shadowSize / 3
        blur: root.shadowSize
        color: root.shadow
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: root.base
    }

    Shape {
        id: sheen

        // The gradient runs at 145 degrees, from corner to corner.
        readonly property real dx: 0.574 * (0.574 * width + 0.819 * height) / 2
        readonly property real dy: 0.819 * (0.574 * width + 0.819 * height) / 2

        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: sheen.width / 2 - sheen.dx
                y1: sheen.height / 2 - sheen.dy
                x2: sheen.width / 2 + sheen.dx
                y2: sheen.height / 2 + sheen.dy

                GradientStop { position: 0; color: root.sheenStart }
                GradientStop { position: 1; color: root.sheenEnd }
            }

            PathRectangle {
                width: sheen.width
                height: sheen.height
                radius: root.radius
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.color: root.edge
    }

    Rectangle {
        x: root.radius / 2
        y: 1
        width: root.width - root.radius
        height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal

            GradientStop { position: 0; color: "transparent" }
            GradientStop { position: 0.25; color: Qt.rgba(1, 1, 1, root.highlight) }
            GradientStop { position: 0.75; color: Qt.rgba(1, 1, 1, root.highlight) }
            GradientStop { position: 1; color: "transparent" }
        }
    }

    Rectangle {
        x: root.radius / 2
        y: root.height - 2
        width: root.width - root.radius
        height: 1
        color: root.lowerEdge
    }
}

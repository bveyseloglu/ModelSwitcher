import QtQuick
import QtQuick.Shapes
import ModelSwitcher

// Eject symbol: a triangle above a bar. Its size follows the width.
Item {
    id: icon

    property color color: Theme.text
    readonly property real unit: width / 10

    implicitWidth: 10
    implicitHeight: 9 * unit

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        // The outline rounds the corners of the triangle.
        ShapePath {
            strokeWidth: icon.unit
            strokeColor: icon.color
            fillColor: icon.color
            joinStyle: ShapePath.RoundJoin

            PathMove { x: 5 * icon.unit; y: 0.5 * icon.unit }
            PathLine { x: 9.5 * icon.unit; y: 5 * icon.unit }
            PathLine { x: 0.5 * icon.unit; y: 5 * icon.unit }
            PathLine { x: 5 * icon.unit; y: 0.5 * icon.unit }
        }
    }

    Rectangle {
        y: 7 * icon.unit
        width: icon.width
        height: 2 * icon.unit
        radius: icon.unit
        color: icon.color
    }
}

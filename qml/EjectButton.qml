import QtQuick
import QtQuick.Shapes

// Eject icon and text, both in the same color.
GlassButton {
    id: button

    readonly property color contentColor: enabled ? textColor : offTextColor

    text: qsTr("Eject")
    textColor: Theme.error

    contentItem: Item {
        Row {
            anchors.centerIn: parent
            spacing: 6

            Shape {
                anchors.verticalCenter: parent.verticalCenter
                width: 10
                height: 9
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeWidth: -1
                    fillColor: button.contentColor

                    // Triangle
                    PathMove { x: 5; y: 0 }
                    PathLine { x: 10; y: 5 }
                    PathLine { x: 0; y: 5 }
                    PathLine { x: 5; y: 0 }

                    // Bar
                    PathMove { x: 0; y: 7 }
                    PathLine { x: 10; y: 7 }
                    PathLine { x: 10; y: 9 }
                    PathLine { x: 0; y: 9 }
                    PathLine { x: 0; y: 7 }
                }
            }

            Text {
                text: button.text
                font: button.font
                color: button.contentColor
            }
        }
    }
}

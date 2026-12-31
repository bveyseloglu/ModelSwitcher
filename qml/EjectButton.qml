import QtQuick
import QtQuick.Shapes

// Eject icon and text in the same color, on glass with a hint of that color.
GlassButton {
    id: button

    readonly property color contentColor: enabled ? textColor : offTextColor

    text: qsTr("Eject")
    textColor: Theme.error
    font.weight: Font.DemiBold
    edge: Qt.alpha(Theme.error, 0.4)

    glass.implicitWidth: 76
    glass.sheenStart: enabled ? Qt.alpha(Theme.error, lit ? 0.26 : 0.15) : "#12ffffff"
    glass.sheenEnd: enabled ? Qt.alpha(Theme.error, lit ? 0.12 : 0.05) : "#06ffffff"

    contentItem: Item {
        Row {
            anchors.centerIn: parent
            spacing: 7

            Item {
                anchors.verticalCenter: parent.verticalCenter
                width: 10
                height: 9

                Shape {
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer

                    // The outline rounds the corners of the triangle.
                    ShapePath {
                        strokeWidth: 1
                        strokeColor: button.contentColor
                        fillColor: button.contentColor
                        joinStyle: ShapePath.RoundJoin

                        PathMove { x: 5; y: 0.5 }
                        PathLine { x: 9.5; y: 5 }
                        PathLine { x: 0.5; y: 5 }
                        PathLine { x: 5; y: 0.5 }
                    }
                }

                Rectangle {
                    y: 7
                    width: 10
                    height: 2
                    radius: 1
                    color: button.contentColor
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

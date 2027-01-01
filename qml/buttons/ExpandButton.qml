import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes
import ModelSwitcher

// Bottom row of the model list: shows all models, or only the current one.
AbstractButton {
    id: button

    property bool expanded: false
    readonly property color textColor: hovered || visualFocus ? Theme.text : Theme.dim

    implicitHeight: 24
    text: expanded ? qsTr("Show less") : qsTr("Expand all")

    contentItem: Item {
        Row {
            anchors.centerIn: parent
            spacing: 6

            Text {
                text: button.text
                font.pixelSize: 11
                font.underline: button.visualFocus
                color: button.textColor
            }

            Shape {
                anchors.verticalCenter: parent.verticalCenter
                width: 8
                height: 4
                rotation: button.expanded ? 180 : 0
                preferredRendererType: Shape.CurveRenderer

                Behavior on rotation { NumberAnimation { duration: 250; easing.type: Easing.InOutCubic } }

                ShapePath {
                    strokeWidth: 1.2
                    strokeColor: button.textColor
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    PathMove { x: 0; y: 0 }
                    PathLine { x: 4; y: 4 }
                    PathLine { x: 8; y: 0 }
                }
            }
        }
    }
}

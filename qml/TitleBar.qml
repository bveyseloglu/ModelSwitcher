import QtQuick
import QtQuick.Shapes

// Replaces the Windows title bar: drag it to move the window.
Item {
    id: root

    readonly property Window window: Window.window

    signal aboutRequested

    implicitHeight: 40

    Item {
        anchors { left: parent.left; right: buttons.left; top: parent.top; bottom: parent.bottom }

        DragHandler {
            target: null
            onActiveChanged: {
                if (active)
                    root.window.startSystemMove()
            }
        }
    }

    Text {
        anchors { left: parent.left; leftMargin: 22; verticalCenter: parent.verticalCenter }
        text: root.window?.title ?? ""
        font.pixelSize: 12
        font.weight: Font.DemiBold
        color: root.window?.active ? Theme.text : Theme.dim
    }

    Row {
        id: buttons

        anchors { right: parent.right; top: parent.top }

        TitleButton {
            id: aboutButton

            Accessible.name: qsTr("About")
            onClicked: root.aboutRequested()

            // The letter i in a circle, on whole pixels.
            Rectangle {
                anchors.centerIn: parent
                width: 15
                height: 15
                radius: 7.5
                color: "transparent"
                border.color: aboutButton.iconColor

                Rectangle { x: 7; y: 4; width: 1; height: 1; color: aboutButton.iconColor }
                Rectangle { x: 7; y: 6; width: 1; height: 5; color: aboutButton.iconColor }
            }
        }

        TitleButton {
            id: minimizeButton

            Accessible.name: qsTr("Minimize")
            onClicked: root.window.showMinimized()

            Rectangle {
                anchors.centerIn: parent
                width: 10
                height: 1
                color: minimizeButton.iconColor
            }
        }

        TitleButton {
            id: closeButton

            hoverColor: "#c42b1c"
            downColor: "#b3271a"
            Accessible.name: qsTr("Close")
            onClicked: root.window.close()

            Shape {
                anchors.centerIn: parent
                width: 9
                height: 9
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeWidth: 1.2
                    strokeColor: closeButton.iconColor
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap

                    PathMove { x: 0; y: 0 }
                    PathLine { x: 9; y: 9 }
                    PathMove { x: 9; y: 0 }
                    PathLine { x: 0; y: 9 }
                }
            }
        }
    }
}

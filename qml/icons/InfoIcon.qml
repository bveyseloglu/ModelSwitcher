import QtQuick
import ModelSwitcher

// The letter i in a circle, on whole pixels.
Rectangle {
    id: icon

    property color iconColor: Theme.text

    implicitWidth: 15
    implicitHeight: 15
    radius: 7.5
    color: "transparent"
    border.color: iconColor

    Rectangle { x: 7; y: 4; width: 1; height: 1; color: icon.iconColor }
    Rectangle { x: 7; y: 6; width: 1; height: 5; color: icon.iconColor }
}

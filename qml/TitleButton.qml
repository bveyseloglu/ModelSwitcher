import QtQuick
import QtQuick.Controls.Basic

// Minimize or close button; the icon is its child.
AbstractButton {
    id: button

    property color hoverColor: Theme.text
    readonly property color iconColor: hovered ? hoverColor : Theme.dim

    implicitWidth: 28
    implicitHeight: 22
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        radius: 6
        color: button.hovered ? Qt.alpha(button.hoverColor, button.down ? 0.2 : 0.12) : "transparent"
        border.width: button.hovered ? 1 : 0
        border.color: Qt.alpha(button.hoverColor, 0.25)
    }
}

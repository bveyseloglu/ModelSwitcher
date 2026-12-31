import QtQuick
import QtQuick.Controls.Basic

// Minimize or close button; the icon is its child. Size and hover colors are those of a Windows title bar.
AbstractButton {
    id: button

    property color hoverColor: "#12ffffff"
    property color downColor: "#0bffffff"
    readonly property color iconColor: hovered ? "white" : Theme.dim

    implicitWidth: 46
    implicitHeight: 32
    focusPolicy: Qt.NoFocus

    background: Rectangle {
        color: button.down ? button.downColor : button.hovered ? button.hoverColor : "transparent"
    }
}

import QtQuick
import QtQuick.Controls.Basic

// Minimize or close button; the icon is its child. The clickable area is as large as on a Windows title bar,
// while the highlight is smaller.
AbstractButton {
    id: button

    property color hoverColor: Theme.text
    readonly property color iconColor: hovered ? hoverColor : Theme.dim

    implicitWidth: 46
    implicitHeight: 32
    focusPolicy: Qt.NoFocus

    background: Item {
        Rectangle {
            anchors.centerIn: parent
            width: 28
            height: 22
            radius: 6
            color: button.hovered ? Qt.alpha(button.hoverColor, button.down ? 0.2 : 0.12) : "transparent"
            border.width: button.hovered ? 1 : 0
            border.color: Qt.alpha(button.hoverColor, 0.25)
        }
    }
}

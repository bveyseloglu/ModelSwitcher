import QtQuick
import ModelSwitcher

// The red button with the eject icon in the color of its text.
RedButton {
    id: button

    readonly property color contentColor: enabled ? textColor : offTextColor

    text: qsTr("Eject")
    glass.implicitWidth: 76

    contentItem: Item {
        Row {
            anchors.centerIn: parent
            spacing: 7

            EjectIcon {
                anchors.verticalCenter: parent.verticalCenter
                color: button.contentColor
            }

            Text {
                text: button.text
                font: button.font
                color: button.contentColor
            }
        }
    }
}

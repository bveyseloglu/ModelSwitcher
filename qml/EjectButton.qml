import QtQuick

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

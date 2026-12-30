import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

// Asks before a running model is ejected.
Popup {
    id: dialog

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(320, parent.width - 32)
    padding: 18
    modal: true
    focus: true
    onOpened: noButton.forceActiveFocus(Qt.PopupFocusReason)

    Connections {
        target: Switcher

        // The model can stop by itself while the question is open.
        function onChanged() {
            if (Switcher.state !== Switcher.Ready)
                dialog.close()
        }
    }

    Overlay.modal: Rectangle {
        color: Theme.dimmer
    }

    background: Glass {
        base: Theme.dialog
        radius: 14
        shadow: "#90000000"
        shadowSize: 28
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: 150; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: 100 }
    }

    contentItem: ColumnLayout {
        spacing: 6

        Label {
            Layout.fillWidth: true
            text: qsTr("Eject the model?")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("%1 is running. Ejecting it stops any reply it is writing.").arg(Switcher.activeLabel)
            wrapMode: Text.Wrap
            font.pixelSize: 12
            color: Theme.dim
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.topMargin: 10
            spacing: 8

            GlassButton {
                text: qsTr("Yes")
                textColor: Theme.error
                glass.base: Theme.dialog
                onClicked: {
                    dialog.close()
                    Switcher.eject()
                }
            }

            GlassButton {
                id: noButton

                text: qsTr("No")
                glass.base: Theme.dialog
                onClicked: dialog.close()
            }
        }
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

// Shown at the start while there are no models: how to set the app up. Closing it exits the app (Main.qml), which
// is of no use without models and reads the list only at the start.
GlassDialog {
    id: dialog

    width: 344
    closePolicy: Popup.CloseOnEscape    // a click next to it would lose the instructions
    onOpened: copyButton.forceActiveFocus(Qt.PopupFocusReason)

    RowLayout {
        spacing: 9

        InfoIcon {}

        Label {
            Layout.fillWidth: true
            text: qsTr("Set up ModelSwitcher")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
    }

    Label {
        Layout.fillWidth: true
        text: qsTr("Open the application's folder with your frontier AI (such as Claude). Use the given prompt to configure your ModelSwitcher. Start ModelSwitcher again when the setup is done.\n\nIf you do not have any AI available at the moment, you can take a look at the docs folder.")
        wrapMode: Text.Wrap
        font.pixelSize: 12
        color: Theme.dialogDim
    }

    RowLayout {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 10
        spacing: 8

        GlassButton {
            text: qsTr("Open Docs")
            glass.implicitWidth: 84
            glass.base: Theme.dialogButton
            onClicked: Switcher.openFolder("docs")
        }

        GlassButton {
            id: copyButton

            text: copied.running ? qsTr("Copied") : qsTr("Copy Prompt")
            glass.implicitWidth: 100
            glass.base: Theme.dialogButton
            onClicked: {
                Switcher.copySetupPrompt()
                copied.restart()
            }

            Timer {
                id: copied

                interval: 2000
            }
        }

        RedButton {
            text: qsTr("Exit")
            glass.base: Theme.dialogButton
            onClicked: dialog.close()
        }
    }
}

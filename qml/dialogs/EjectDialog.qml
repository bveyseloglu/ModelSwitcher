import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

// Asks before a running model is ejected.
GlassDialog {
    id: dialog

    property string model   // kept while the dialog fades out, when no model is active anymore

    onAboutToShow: model = Switcher.activeLabel
    onOpened: noButton.forceActiveFocus(Qt.PopupFocusReason)

    Connections {
        target: Switcher

        // The model can stop by itself while the question is open.
        function onChanged() {
            if (Switcher.state !== Switcher.Ready)
                dialog.close()
        }
    }

    RowLayout {
        spacing: 9

        EjectIcon {
            Layout.preferredWidth: 14
            color: Theme.text
        }

        Label {
            Layout.fillWidth: true
            text: qsTr("Eject the model?")
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: Theme.text
        }
    }

    Label {
        Layout.fillWidth: true
        text: qsTr("%1 is running. Ejecting it stops any reply it is writing.").arg(dialog.model)
        wrapMode: Text.Wrap
        font.pixelSize: 12
        color: Theme.dialogDim
    }

    RowLayout {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 10
        spacing: 8

        GlassButton {
            text: qsTr("Yes")
            textColor: Theme.error
            glass.base: Theme.dialogButton
            onClicked: {
                dialog.close()
                Switcher.eject()
            }
        }

        GlassButton {
            id: noButton

            text: qsTr("No")
            glass.base: Theme.dialogButton
            onClicked: dialog.close()
        }
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

GlassDialog {
    id: dialog

    required property date buildDate

    onOpened: closeButton.forceActiveFocus(Qt.PopupFocusReason)

    RowLayout {
        spacing: 16

        Image {
            Layout.preferredWidth: 64
            Layout.preferredHeight: 64
            source: "qrc:/modelswitcher.ico"
            currentFrame: 7     // the largest size in the file, 256 pixels
            mipmap: true
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                text: "ModelSwitcher"
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: Theme.text
            }

            Label {
                text: qsTr("Version %1").arg(Qt.application.version)
                font.pixelSize: 12
                color: Theme.dialogDim
            }

            Label {
                // In English, like the rest of the window.
                text: qsTr("Built on %1").arg(dialog.buildDate.toLocaleString(Qt.locale("en_US"), "d MMMM yyyy, HH:mm"))
                font.pixelSize: 12
                color: Theme.dialogDim
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Config: %1").arg(Switcher.configPath)
                elide: Text.ElideMiddle
                font.pixelSize: 12
                color: Theme.dialogDim
            }
        }
    }

    GlassButton {
        id: closeButton

        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 10
        text: qsTr("Close")
        glass.base: Theme.dialogButton
        onClicked: dialog.close()
    }
}

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

GlassDialog {
    id: dialog

    required property date buildDate
    property string computer

    width: 350
    onAboutToShow: computer = Switcher.computerSpecs()
    onOpened: closeButton.forceActiveFocus(Qt.PopupFocusReason)

    component Name: Label {
        font.pixelSize: 12
        font.weight: Font.DemiBold
        color: Theme.text
    }

    component Value: Label {
        Layout.fillWidth: true
        elide: Text.ElideRight
        font.pixelSize: 12
        color: Theme.dialogDim
    }

    RowLayout {
        spacing: 14

        Image {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 48
            source: "qrc:/modelswitcher.ico"
            currentFrame: 7     // the largest size in the file, 256 pixels
            mipmap: true
        }

        ColumnLayout {
            spacing: 2

            Label {
                text: "ModelSwitcher"
                font.pixelSize: 17
                font.weight: Font.DemiBold
                color: Theme.text
            }

            Value {
                text: qsTr("Version %1").arg(Qt.application.version)
            }
        }
    }

    GridLayout {
        Layout.topMargin: 10
        columns: 2
        columnSpacing: 14
        rowSpacing: 6

        Name { text: qsTr("Built") }
        Value {
            // In English, like the rest of the window.
            text: dialog.buildDate.toLocaleString(Qt.locale("en_US"), "d MMMM yyyy, HH:mm")
        }

        Name { text: qsTr("Config") }
        Value {
            text: Switcher.configPath
            elide: Text.ElideMiddle
        }

        Name { text: qsTr("PC") }
        Value { text: dialog.computer }

        Name { text: qsTr("Uses") }
        Value { text: qsTr("Qt %1, under the LGPL v3").arg(Switcher.qtVersion) }
    }

    RowLayout {
        Layout.alignment: Qt.AlignRight
        Layout.topMargin: 10
        spacing: 8

        GlassButton {
            text: qsTr("Licenses")
            glass.base: Theme.dialogButton
            onClicked: Switcher.openFolder("licenses")
        }

        GitHubButton {}

        GlassButton {
            id: closeButton

            text: qsTr("Close")
            glass.base: Theme.dialogButton
            onClicked: dialog.close()
        }
    }
}

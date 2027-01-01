import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ModelSwitcher

Item {
    id: root

    required property var modelData
    required property int index
    property real open: 1               // 0: hidden, 1: shown
    property real lineOpacity: 1        // of the line above

    signal ejectRequested()

    implicitHeight: Theme.rowHeight * open
    visible: open > 0
    opacity: open
    clip: open < 1

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 10; rightMargin: 10 }
        height: 1
        color: Theme.line
        visible: root.index > 0
        opacity: root.lineOpacity
    }

    RowLayout {
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 10; rightMargin: 8 }
        height: Theme.rowHeight
        spacing: 6

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            Label {
                Layout.fillWidth: true
                text: root.modelData.name
                elide: Text.ElideRight
                font.pixelSize: 13
                font.weight: Font.DemiBold
                color: Theme.text
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("%1 · %2 · %3 GB").arg(root.modelData.variant).arg(root.modelData.engine).arg(root.modelData.size.toFixed(1))
                elide: Text.ElideRight
                font.pixelSize: 11
                color: Theme.dim
            }
        }

        Repeater {
            model: root.modelData.columns

            // A dash if the model has no setup with this context size.
            Loader {
                id: cell

                required property var modelData

                Layout.preferredWidth: Theme.columnWidth
                sourceComponent: modelData ? button : dash

                Component {
                    id: button

                    ConfigButton {
                        modelData: cell.modelData
                        onEjectRequested: root.ejectRequested()
                    }
                }

                Component {
                    id: dash

                    Label {
                        text: "–"
                        horizontalAlignment: Text.AlignHCenter
                        font.pixelSize: 13
                        color: Theme.dim
                    }
                }
            }
        }
    }
}

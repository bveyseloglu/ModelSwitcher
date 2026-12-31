import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    required property var modelData
    required property int index

    signal ejectRequested()

    implicitHeight: 46

    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top; leftMargin: 10; rightMargin: 10 }
        height: 1
        color: Theme.line
        visible: root.index > 0
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 8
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
            model: root.modelData.configs

            ConfigButton {
                Layout.preferredWidth: Theme.columnWidth
                onEjectRequested: root.ejectRequested()
            }
        }
    }
}

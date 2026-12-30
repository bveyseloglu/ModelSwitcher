import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

ApplicationWindow {
    id: window

    readonly property bool busy: Switcher.state === Switcher.Loading || Switcher.state === Switcher.Ejecting

    width: 400
    height: content.implicitHeight + 24
    minimumWidth: 380
    minimumHeight: content.implicitHeight + 24
    maximumHeight: content.implicitHeight + 24
    visible: true
    title: "Model Switcher"
    color: Theme.window

    ColumnLayout {
        id: content

        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        RowLayout {
            Layout.rightMargin: 8
            Layout.leftMargin: 10
            spacing: 6

            Label {
                Layout.fillWidth: true
                text: qsTr("Latest tok/s")
                font.pixelSize: 11
                color: Theme.dim
            }

            Repeater {
                model: [qsTr("128K"), qsTr("256K")]

                Label {
                    required property string modelData

                    Layout.preferredWidth: Theme.columnWidth
                    text: modelData
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 11
                    font.bold: true
                    color: Theme.dim
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: rows.implicitHeight
            radius: 8
            color: Theme.panel
            border.color: Theme.line

            ColumnLayout {
                id: rows

                anchors.fill: parent
                spacing: 0

                Repeater {
                    model: Switcher.models

                    ModelRow {
                        Layout.fillWidth: true
                    }
                }
            }
        }

        SpeedGraph {
            Layout.fillWidth: true
        }

        RowLayout {
            Layout.leftMargin: 10
            Layout.rightMargin: 10

            Repeater {
                model: [qsTr("CPU"), qsTr("GPU"), qsTr("Memory")]

                RowLayout {
                    id: usage

                    required property string modelData
                    required property int index
                    readonly property int percent: [Switcher.cpuPercent, Switcher.gpuPercent, Switcher.memoryPercent][index]

                    Layout.fillWidth: index > 0
                    spacing: 5

                    Item {
                        Layout.fillWidth: true
                        visible: usage.index > 0
                    }

                    Label {
                        text: usage.modelData
                        font.pixelSize: 11
                        color: Theme.dim
                    }

                    Label {
                        Layout.preferredWidth: 30   // room for 100%, so the names don't move
                        text: usage.percent < 0 ? "–" : qsTr("%1%").arg(usage.percent)
                        horizontalAlignment: Text.AlignRight
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: Theme.text
                    }
                }
            }
        }

        RowLayout {
            Layout.leftMargin: 10
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
                color: window.busy ? Theme.busy
                     : Switcher.state === Switcher.Ready ? Theme.accent
                     : Switcher.state === Switcher.Failed ? Theme.error : Theme.dim

                SequentialAnimation on opacity {
                    running: window.busy
                    loops: Animation.Infinite
                    alwaysRunToEnd: true

                    OpacityAnimator { to: 0.25; duration: 500 }
                    OpacityAnimator { to: 1; duration: 500 }
                }
            }

            Label {
                id: status

                Layout.fillWidth: true
                text: Switcher.message
                wrapMode: Text.Wrap
                maximumLineCount: 4
                elide: Text.ElideRight
                font.pixelSize: 12
                color: Switcher.state === Switcher.Failed ? Theme.error : Theme.text
            }

            Button {
                id: ejectButton

                text: qsTr("Eject")
                enabled: Switcher.loaded
                font.pixelSize: 12
                onClicked: Switcher.eject()

                ToolTip.visible: hovered && enabled
                ToolTip.delay: 600
                ToolTip.text: qsTr("Unload the model. Closing the window does the same.")

                contentItem: Text {
                    text: ejectButton.text
                    font: ejectButton.font
                    color: ejectButton.enabled ? Theme.error : Theme.dim
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    implicitWidth: 68
                    implicitHeight: 28
                    radius: 6
                    color: ejectButton.hovered && ejectButton.enabled ? Theme.controlHover : Theme.control
                    border.width: ejectButton.visualFocus ? 1 : 0
                    border.color: Theme.text
                }
            }
        }
    }
}

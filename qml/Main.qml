import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

ApplicationWindow {
    id: window

    readonly property bool busy: Switcher.state === Switcher.Loading || Switcher.state === Switcher.Ejecting

    readonly property int fullHeight: titleBar.height + content.implicitHeight + content.anchors.margins

    function requestEject() {
        if (Switcher.state === Switcher.Ready)
            ejectDialog.open()
        else
            Switcher.eject()    // still loading: nothing to lose
    }

    width: 400
    height: fullHeight
    minimumWidth: 380
    minimumHeight: fullHeight
    maximumHeight: fullHeight
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint | Qt.WindowMinimizeButtonHint
    visible: true
    title: "Model Switcher"
    color: Theme.window

    EjectDialog {
        id: ejectDialog
    }

    TitleBar {
        id: titleBar

        anchors { left: parent.left; right: parent.right; top: parent.top }
    }

    // Without the Windows frame, the left and right edges need their own resize areas. The height is fixed.
    Repeater {
        model: [Qt.LeftEdge, Qt.RightEdge]

        MouseArea {
            required property int modelData

            x: modelData === Qt.LeftEdge ? 0 : window.width - width
            width: 5
            height: window.height
            cursorShape: Qt.SizeHorCursor
            onPressed: window.startSystemResize(modelData)
        }
    }

    ColumnLayout {
        id: content

        anchors { left: parent.left; right: parent.right; top: titleBar.bottom; bottom: parent.bottom }
        anchors.margins: 12
        anchors.topMargin: 0
        spacing: 8

        RowLayout {
            Layout.rightMargin: 8
            Layout.leftMargin: 10
            spacing: 6

            Item {
                Layout.fillWidth: true
            }

            Repeater {
                model: Switcher.models[0]?.configs ?? []

                Label {
                    required property var modelData

                    Layout.preferredWidth: Theme.columnWidth
                    text: qsTr("%1K").arg(Math.round(modelData.context / 1024))
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: 11
                    font.bold: true
                    color: Theme.dim
                }
            }
        }

        GlassPanel {
            Layout.fillWidth: true
            implicitHeight: rows.implicitHeight

            ColumnLayout {
                id: rows

                anchors.fill: parent
                spacing: 0

                Repeater {
                    model: Switcher.models

                    ModelRow {
                        Layout.fillWidth: true
                        onEjectRequested: window.requestEject()
                    }
                }
            }
        }

        SpeedGraph {
            Layout.fillWidth: true
        }

        GlassPanel {
            Layout.fillWidth: true
            implicitHeight: 34

            RowLayout {
                anchors.fill: parent
                spacing: 0

                Repeater {
                    model: [qsTr("CPU"), qsTr("GPU"), qsTr("Memory")]

                    Item {
                        id: usage

                        required property string modelData
                        required property int index
                        readonly property int percent: [Switcher.cpuPercent, Switcher.gpuPercent, Switcher.memoryPercent][index]

                        // The same preferred width for all gives three equal cells.
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1

                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 1
                            height: 14
                            color: Theme.line
                            visible: usage.index > 0
                        }

                        Row {
                            anchors.centerIn: parent
                            spacing: 6

                            Label {
                                text: usage.modelData
                                font.pixelSize: 12
                                color: Theme.dim
                            }

                            Label {
                                width: 32   // room for 100%, so the texts don't move
                                text: usage.percent < 0 ? "–" : qsTr("%1%").arg(usage.percent)
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                                color: Theme.text
                            }
                        }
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

            GlassButton {
                text: qsTr("Eject")
                textColor: Theme.error
                glass.base: Theme.window
                enabled: Switcher.loaded
                onClicked: window.requestEject()

                ToolTip.visible: hovered && enabled
                ToolTip.delay: 600
                ToolTip.text: qsTr("Unload the model. Closing the window does the same.")
            }
        }
    }
}

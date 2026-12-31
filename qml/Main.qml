import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ModelSwitcher

ApplicationWindow {
    id: window

    readonly property bool busy: Switcher.state === Switcher.Loading || Switcher.state === Switcher.Ejecting

    required property date buildDate    // set by main.cpp

    readonly property color frameColor: borderFlash.frameColor  // of the window's border; main.cpp reads it

    // Room for three context sizes; each further one makes the window wider.
    readonly property int fullWidth: 400 + Math.max(0, Switcher.contextColumns.length - 3) * (Theme.columnWidth + 6)
    readonly property int fullHeight: titleBar.height + content.implicitHeight + content.anchors.margins

    // The model list shows one model until it is expanded.
    property int currentModel: Math.max(0, modelOf(Switcher.lastUsedId))
    property bool expanded: false
    property real expansion: expanded ? 1 : 0
    readonly property string activeId: Switcher.activeId

    Behavior on expansion { NumberAnimation { duration: 250; easing.type: Easing.InOutCubic } }

    onActiveIdChanged: {
        if (activeId === "")
            return
        currentModel = modelOf(activeId)
        expanded = false
    }

    function modelOf(id) {
        return Switcher.models.findIndex(model => model.configs.some(config => config.id === id))
    }

    function requestEject() {
        if (Switcher.state === Switcher.Ready)
            ejectDialog.open()
        else
            Switcher.eject()    // still loading: nothing to lose
    }

    // Fixed size. The limits change in this order, as Windows cuts a height that is outside of them.
    onFullHeightChanged: {
        if (fullHeight > height) {
            maximumHeight = fullHeight
            height = fullHeight
            minimumHeight = fullHeight
        }
    }

    // Shrinks two frames later than the content: Windows resizes the window before the new picture is on the screen,
    // which would cut off the bottom row.
    FrameAnimation {
        property var heights: []

        running: window.fullHeight < window.height
        onRunningChanged: heights = []
        onTriggered: {
            heights.push(window.fullHeight)
            if (heights.length <= 2)
                return
            const height = Math.max(heights.shift(), window.fullHeight)     // the content may be growing again
            window.minimumHeight = height
            window.height = height
            window.maximumHeight = height
        }
    }

    width: fullWidth
    minimumWidth: fullWidth
    maximumWidth: fullWidth
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.WindowSystemMenuHint | Qt.WindowMinimizeButtonHint
    title: "ModelSwitcher"
    color: Theme.window

    BorderFlash {
        id: borderFlash
    }

    EjectDialog {
        id: ejectDialog
    }

    AboutDialog {
        id: aboutDialog

        buildDate: window.buildDate
    }

    SetupDialog {
        id: setupDialog

        onAboutToHide: window.close()
    }

    Component.onCompleted: {
        if (Switcher.needsSetup)
            setupDialog.open()
    }

    TitleBar {
        id: titleBar

        anchors { left: parent.left; right: parent.right; top: parent.top }
        onAboutRequested: aboutDialog.open()
    }

    ColumnLayout {
        id: content

        // Not to the bottom: while the window is resized, the layout would spread the difference between the panels.
        anchors { left: parent.left; right: parent.right; top: titleBar.bottom }
        anchors.margins: 12
        anchors.topMargin: 0
        spacing: 8

        GlassPanel {
            Layout.fillWidth: true
            implicitHeight: rows.implicitHeight

            // Not a layout: it would round the height of each row, and the animation would jump.
            Column {
                id: rows

                width: parent.width

                // Heading: the context size of each column.
                Item {
                    width: parent.width
                    height: 26
                    visible: Switcher.models.length > 0

                    RowLayout {
                        anchors { fill: parent; leftMargin: 10; rightMargin: 8 }
                        spacing: 6

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Model")
                            font.pixelSize: 11
                            font.bold: true
                            color: Theme.dim
                        }

                        Repeater {
                            model: Switcher.contextColumns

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
                        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 10; rightMargin: 10 }
                        height: 1
                        color: Theme.line
                    }
                }

                ModelList {
                    width: parent.width
                    currentModel: window.currentModel
                    expanded: window.expanded
                    expansion: window.expansion
                    onEjectRequested: window.requestEject()
                }

                Rectangle {
                    x: 10
                    width: parent.width - 20
                    height: 1
                    color: Theme.line
                    visible: expandButton.visible
                }

                ExpandButton {
                    id: expandButton

                    width: parent.width
                    visible: Switcher.models.length > 1
                    expanded: window.expanded
                    onClicked: window.expanded = !window.expanded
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
                text: Switcher.message.replace(/\s+/g, " ")
                maximumLineCount: 1
                elide: Text.ElideRight
                font.pixelSize: 12
                color: Switcher.state === Switcher.Failed ? Theme.error : Theme.text

                HoverHandler {
                    id: statusHover
                }

                // The whole text, if it doesn't fit.
                GlassToolTip {
                    visible: statusHover.hovered && status.truncated
                    delay: 300
                    text: status.text
                }
            }

            EjectButton {
                glass.base: Theme.window
                enabled: Switcher.loaded
                onClicked: window.requestEject()
            }
        }
    }
}

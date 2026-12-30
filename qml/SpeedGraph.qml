import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import ModelSwitcher

// Write speed over the last minutes, with the current and average speed above it.
Rectangle {
    id: root

    readonly property var history: Switcher.speedHistory
    readonly property real peak: history.reduce((highest, sample) => Math.max(highest, sample.y), 0)
    readonly property int scaleTop: Math.max(20, Math.ceil(peak / 20) * 20)
    readonly property bool writing: Switcher.speed > 0
    readonly property int minutes: Switcher.historySeconds / 60

    function pointAt(sample) {
        return Qt.point(plot.width * (1 - sample.x / Switcher.historySeconds), plot.height * (1 - sample.y / scaleTop))
    }

    implicitHeight: column.implicitHeight + 16
    radius: 8
    color: Theme.panel
    border.color: Theme.line

    ColumnLayout {
        id: column

        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8; leftMargin: 10; rightMargin: 10 }
        spacing: 4

        RowLayout {
            spacing: 4

            Label {
                text: root.writing ? Switcher.speed.toFixed(1) : "–"
                font.pixelSize: 18
                font.weight: Font.DemiBold
                color: root.writing ? Theme.text : Theme.dim
            }

            Label {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignBaseline
                text: qsTr("tok/s now")
                font.pixelSize: 11
                color: Theme.dim
            }

            Label {
                Layout.alignment: Qt.AlignBaseline
                text: Switcher.averageSpeed > 0 ? qsTr("%1 min average %2").arg(root.minutes).arg(Switcher.averageSpeed.toFixed(1))
                                                : qsTr("%1 min average –").arg(root.minutes)
                font.pixelSize: 11
                color: Theme.dim
            }
        }

        Item {
            id: plot

            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Accessible.role: Accessible.Chart
            Accessible.name: qsTr("Write speed over the last %1 minutes").arg(root.minutes)

            Repeater {
                model: 3

                Rectangle {
                    required property int index

                    y: Math.round(plot.height * index / 2)
                    width: plot.width
                    height: 1
                    color: Theme.line
                }
            }

            Shape {
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer
                visible: root.history.length > 1

                ShapePath {
                    strokeWidth: 2
                    strokeColor: Theme.accent
                    fillColor: "transparent"
                    joinStyle: ShapePath.RoundJoin
                    capStyle: ShapePath.RoundCap

                    PathPolyline { path: root.history.map(root.pointAt) }
                }
            }

            Label {
                y: 2
                text: root.scaleTop
                font.pixelSize: 10
                color: Theme.dim
            }

            HoverHandler {
                id: hover

                readonly property real secondsAgo: (1 - point.position.x / plot.width) * Switcher.historySeconds
                readonly property var sample: hovered && root.history.length > 0 && secondsAgo <= root.history[0].x
                    ? root.history.reduce((best, s) => Math.abs(s.x - secondsAgo) < Math.abs(best.x - secondsAgo) ? s : best)
                    : null
            }

            Rectangle {
                visible: hover.sample !== null
                x: hover.sample ? Math.round(root.pointAt(hover.sample).x) : 0
                width: 1
                height: plot.height
                color: Theme.dim

                ToolTip.visible: visible
                ToolTip.text: hover.sample ? qsTr("%1 tok/s, %2 s ago").arg(hover.sample.y.toFixed(1)).arg(Math.round(hover.sample.x)) : ""
            }
        }

        // Time axis, with the time frames in the middle.
        Item {
            Layout.fillWidth: true
            implicitHeight: 16

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("%1 min ago").arg(root.minutes)
                font.pixelSize: 10
                color: Theme.dim
            }

            Row {
                anchors.centerIn: parent
                spacing: 2

                Repeater {
                    model: [3, 5, 10, 30]

                    AbstractButton {
                        id: frame

                        required property int modelData
                        readonly property bool selected: modelData === root.minutes

                        width: 30
                        height: 16
                        text: qsTr("%1m").arg(modelData)
                        onClicked: Switcher.historySeconds = modelData * 60
                        Accessible.role: Accessible.RadioButton
                        Accessible.checked: selected
                        Accessible.name: qsTr("Show the last %1 minutes").arg(modelData)

                        contentItem: Text {
                            text: frame.text
                            font.pixelSize: 10
                            font.weight: frame.selected ? Font.DemiBold : Font.Normal
                            color: frame.selected || frame.hovered ? Theme.text : Theme.dim
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 5
                            color: frame.selected ? Theme.glassStart : "transparent"
                            border.width: frame.selected || frame.visualFocus ? 1 : 0
                            border.color: frame.visualFocus ? Theme.text : Theme.glassEdgeOff
                        }
                    }
                }
            }

            Label {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                text: qsTr("now")
                font.pixelSize: 10
                color: Theme.dim
            }
        }
    }
}

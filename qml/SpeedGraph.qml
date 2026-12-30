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
                text: Switcher.averageSpeed > 0 ? qsTr("3 min average %1").arg(Switcher.averageSpeed.toFixed(1))
                                                : qsTr("3 min average –")
                font.pixelSize: 11
                color: Theme.dim
            }
        }

        Item {
            id: plot

            Layout.fillWidth: true
            Layout.preferredHeight: 64
            Accessible.role: Accessible.Chart
            Accessible.name: qsTr("Write speed over the last 3 minutes")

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

        RowLayout {
            Label {
                Layout.fillWidth: true
                text: qsTr("3 min ago")
                font.pixelSize: 10
                color: Theme.dim
            }

            Label {
                text: qsTr("now")
                font.pixelSize: 10
                color: Theme.dim
            }
        }
    }
}

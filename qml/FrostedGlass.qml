import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects

// Background of a popup: a pane of glass that blurs the part of the window behind it.
Item {
    id: root

    required property bool active       // the blur needs graphics memory, so it exists only while this is true
    property real radius: 14
    property real shadowSize: 28
    property int reach: 28              // how far the blurred part goes beyond the pane, to catch the colors next to it

    RectangularShadow {
        anchors.fill: parent
        radius: root.radius
        offset.y: Math.round(root.shadowSize / 3)
        blur: root.shadowSize
        color: "#90000000"
    }

    // Keeps the shadow and the sharp window from showing through.
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: Theme.window
    }

    Loader {
        anchors.fill: parent
        active: root.active
        sourceComponent: frost
    }

    Glass {
        anchors.fill: parent
        base: Theme.dialog
        sheenStart: Theme.dialogGlassStart
        edge: Theme.dialogEdge
        highlight: 0.4
        shadow: "transparent"
        radius: root.radius
    }

    // The part of the window behind the pane, blurred and cut to the shape of the glass.
    Component {
        id: frost

        Item {
            id: pane

            ShaderEffectSource {
                id: behind

                anchors.fill: parent
                visible: false
                sourceItem: pane.ApplicationWindow.contentItem
                // The parent is the popup's own item, which is placed in window coordinates.
                sourceRect: Qt.rect((root.parent?.x ?? 0) - root.reach, (root.parent?.y ?? 0) - root.reach,
                                    pane.width + 2 * root.reach, pane.height + 2 * root.reach)
            }

            Rectangle {
                id: shape

                anchors.fill: parent
                radius: root.radius
                visible: false
                layer.enabled: true
            }

            MultiEffect {
                anchors.fill: parent
                source: behind
                autoPaddingEnabled: false
                blurEnabled: true
                blur: 1
                blurMax: 32
                brightness: 0.05
                saturation: 0.6
                maskEnabled: true
                maskSource: shape
                maskThresholdMin: 0.5
                maskSpreadAtMin: 1
            }
        }
    }
}

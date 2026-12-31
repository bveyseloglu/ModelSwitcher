import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

// Base of the dialogs: a pane of frosted glass in the middle of the dimmed window. Its children go below each other.
Popup {
    id: dialog

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(320, parent.width - 32)
    padding: 18
    modal: true
    focus: true

    Overlay.modal: Rectangle {
        color: Theme.dimmer
    }

    background: Item {
        RectangularShadow {
            anchors.fill: parent
            radius: glass.radius
            offset.y: 9
            blur: 28
            color: "#90000000"
        }

        // Keeps the shadow and the sharp window from showing through.
        Rectangle {
            anchors.fill: parent
            radius: glass.radius
            color: Theme.window
        }

        // The blur needs graphics memory, so it exists only while the dialog is visible.
        Loader {
            anchors.fill: parent
            active: dialog.visible
            sourceComponent: frost
        }

        Glass {
            id: glass

            anchors.fill: parent
            base: Theme.dialog
            sheenStart: Theme.dialogGlassStart
            edge: Theme.dialogEdge
            highlight: 0.4
            shadow: "transparent"
            radius: 14
        }
    }

    // The part of the window behind the dialog, blurred and cut to the shape of the glass.
    // It reaches a little beyond the dialog, so that the glass also catches the colors next to it.
    Component {
        id: frost

        Item {
            id: pane

            readonly property int reach: 28

            ShaderEffectSource {
                id: behind

                anchors.fill: parent
                visible: false
                sourceItem: pane.ApplicationWindow.contentItem
                sourceRect: Qt.rect((dialog.parent.width - pane.width) / 2 - pane.reach,
                                    (dialog.parent.height - pane.height) / 2 - pane.reach,
                                    pane.width + 2 * pane.reach, pane.height + 2 * pane.reach)
            }

            Rectangle {
                id: shape

                anchors.fill: parent
                radius: glass.radius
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

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: 150; easing.type: Easing.OutCubic }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: 100 }
    }

    contentItem: ColumnLayout {
        spacing: 6
    }
}

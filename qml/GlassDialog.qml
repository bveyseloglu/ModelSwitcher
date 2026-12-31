import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Base of the dialogs: a pane in the middle of the dimmed window. Its children go below each other.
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

    background: Glass {
        base: Theme.dialog
        radius: 14
        shadow: "#90000000"
        shadowSize: 28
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

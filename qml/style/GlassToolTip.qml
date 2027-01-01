import QtQuick
import QtQuick.Controls.Basic

// Tooltip of frosted glass, like the dialogs.
ToolTip {
    id: tip

    width: Math.min(implicitWidth, 370)     // longer text wraps
    padding: 7
    leftPadding: 10
    rightPadding: 10
    font.pixelSize: 12

    contentItem: Text {
        text: tip.text
        wrapMode: Text.Wrap
        font: tip.font
        color: Theme.text
    }

    background: FrostedGlass {
        active: tip.visible
        radius: 8
        shadowSize: 12
        reach: 8
    }
}

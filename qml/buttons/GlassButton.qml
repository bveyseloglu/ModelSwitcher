import QtQuick
import QtQuick.Controls.Basic
import ModelSwitcher

Button {
    id: button

    property alias glass: pane
    property color textColor: Theme.text
    property color offTextColor: Theme.dim  // while disabled
    property color edge: Theme.glassEdge
    readonly property bool lit: hovered && enabled

    padding: 0
    font.pixelSize: 12
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    transform: Translate { y: button.down ? 1 : 0 }

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.enabled ? button.textColor : button.offTextColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Glass {
        id: pane

        implicitWidth: 68
        implicitHeight: 28
        sheenStart: Qt.rgba(1, 1, 1, button.lit ? 0.2 : button.enabled ? 0.14 : 0.07)
        sheenEnd: Qt.rgba(1, 1, 1, button.lit ? 0.09 : button.enabled ? 0.045 : 0.025)
        edge: button.visualFocus ? Theme.text
            : button.lit ? Qt.lighter(button.edge, 1.3)
            : button.enabled ? button.edge : Theme.glassEdgeOff
        highlight: button.lit ? 0.26 : button.enabled ? 0.18 : 0.07
        shadow: button.enabled ? "#50000000" : "#28000000"
        shadowSize: button.down ? 3 : button.lit ? 11 : 8
    }
}

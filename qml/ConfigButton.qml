import QtQuick
import QtQuick.Controls.Basic
import ModelSwitcher

Button {
    id: button

    required property var modelData
    readonly property bool active: Switcher.activeId === modelData.id
    readonly property bool ready: active && Switcher.state === Switcher.Ready
    readonly property bool lastUsed: enabled && Switcher.lastUsedId === modelData.id  // shown while no model is loaded

    text: Math.round(Switcher.recordedSpeeds[modelData.id] ?? modelData.speed)
    font.pixelSize: 13
    font.weight: Font.DemiBold
    padding: 0
    enabled: Switcher.state === Switcher.Idle || Switcher.state === Switcher.Failed
    onClicked: Switcher.activate(modelData.id)
    Accessible.name: qsTr("%1, %2 tokens per second").arg(modelData.label).arg(text)

    ToolTip.visible: hovered && enabled
    ToolTip.delay: 600
    ToolTip.text: lastUsed ? qsTr("Load %1 (last used)").arg(modelData.label) : qsTr("Load %1").arg(modelData.label)

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.ready ? Theme.accentText : button.active ? Theme.busy : button.enabled ? Theme.text : Theme.dim
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        implicitHeight: 28
        radius: 6
        color: button.ready ? Theme.accent : button.hovered && button.enabled ? Theme.controlHover : Theme.control
        border.width: button.visualFocus || (button.active && !button.ready) || button.lastUsed ? 1 : 0
        border.color: button.visualFocus ? Theme.text : button.lastUsed ? Theme.lastUsed : Theme.busy
    }
}

import QtQuick
import QtQuick.Controls.Basic
import ModelSwitcher

GlassButton {
    id: button

    required property var modelData
    readonly property bool active: Switcher.activeId === modelData.id
    readonly property bool ready: active && Switcher.state === Switcher.Ready
    readonly property bool lastUsed: enabled && Switcher.lastUsedId === modelData.id  // shown while no model is loaded

    text: Math.round(Switcher.recordedSpeeds[modelData.id] ?? modelData.speed)
    font.pixelSize: 13
    font.weight: Font.DemiBold
    enabled: Switcher.state === Switcher.Idle || Switcher.state === Switcher.Failed
    onClicked: Switcher.activate(modelData.id)
    Accessible.name: qsTr("%1, %2 tokens per second").arg(modelData.label).arg(text)

    edge: lastUsed ? Theme.lastUsed : Theme.glassEdge

    ToolTip.visible: hovered && enabled
    ToolTip.delay: 600
    ToolTip.text: lastUsed ? qsTr("Load %1 (last used)").arg(modelData.label) : qsTr("Load %1").arg(modelData.label)

    // The buttons are off while a model is loaded, so the active one gets its colors here.
    states: [
        State {
            name: "ready"
            when: button.ready

            PropertyChanges {
                button.offTextColor: Theme.accentText
                button.glass.sheenStart: Qt.lighter(Theme.accent, 1.2)
                button.glass.sheenEnd: Qt.darker(Theme.accent, 1.2)
                button.glass.edge: Theme.accentEdge
                button.glass.highlight: 0.5
                button.glass.shadow: Theme.accentGlow
                button.glass.shadowSize: 12
            }
        },
        State {
            name: "loading"
            when: button.active

            PropertyChanges {
                button.offTextColor: Theme.busy
                button.glass.sheenStart: Qt.alpha(Theme.busy, 0.22)
                button.glass.sheenEnd: Qt.alpha(Theme.busy, 0.08)
                button.glass.edge: Theme.busy
                button.glass.highlight: 0.18
            }
        }
    ]
}

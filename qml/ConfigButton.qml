import QtQuick
import QtQuick.Controls.Basic
import ModelSwitcher

// Loads its setup; while that setup is loaded or loading, ejects it.
GlassButton {
    id: button

    required property var modelData
    readonly property bool active: Switcher.activeId === modelData.id
    readonly property bool ready: active && Switcher.state === Switcher.Ready
    readonly property bool lastUsed: enabled && !active && Switcher.lastUsedId === modelData.id  // shown while no model is loaded

    signal ejectRequested()

    text: Math.round(Switcher.recordedSpeeds[modelData.id] ?? modelData.speed)
    font.pixelSize: 13
    font.weight: Font.DemiBold
    enabled: active || Switcher.state === Switcher.Idle || Switcher.state === Switcher.Failed
    onClicked: active ? ejectRequested() : Switcher.activate(modelData.id)
    onDoubleClicked: {}     // drops the second click, which would eject the model again
    Accessible.name: qsTr("%1, %2 tokens per second").arg(modelData.label).arg(text)

    edge: lastUsed ? Theme.lastUsed : Theme.glassEdge

    GlassToolTip {
        visible: button.hovered && button.enabled
        delay: 600
        text: button.active ? qsTr("Eject %1").arg(button.modelData.label)
            : button.lastUsed ? qsTr("Load %1 (last used)").arg(button.modelData.label)
            : qsTr("Load %1").arg(button.modelData.label)
    }

    states: [
        State {
            name: "ready"
            when: button.ready

            PropertyChanges {
                button.textColor: Theme.accentText
                button.glass.sheenStart: Qt.lighter(Theme.accent, button.lit ? 1.35 : 1.2)
                button.glass.sheenEnd: Qt.darker(Theme.accent, button.lit ? 1.08 : 1.2)
                button.glass.edge: button.visualFocus ? Theme.text : Theme.accentEdge
                button.glass.highlight: 0.5
                button.glass.shadow: Theme.accentGlow
                button.glass.shadowSize: 12
            }
        },
        State {
            name: "loading"
            when: button.active

            PropertyChanges {
                button.textColor: Theme.busy
                button.glass.sheenStart: Qt.alpha(Theme.busy, button.lit ? 0.32 : 0.22)
                button.glass.sheenEnd: Qt.alpha(Theme.busy, button.lit ? 0.14 : 0.08)
                button.glass.edge: button.visualFocus ? Theme.text : Theme.busy
                button.glass.highlight: 0.18
            }
        }
    ]
}

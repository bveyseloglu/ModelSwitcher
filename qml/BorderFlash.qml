import QtQuick
import ModelSwitcher

// Colors the window's border when the status changes. Yellow stays while a model is loading or ejecting.
// Then the border flashes once, green when the model is ready and red when it failed, or just fades when it is ejected.
// It draws nothing itself: Windows draws the border, and main.cpp gives it the frameColor.
Item {
    id: root

    readonly property color frameColor: mix(Theme.windowEdge, color, strength)

    property color target           // color of the current status
    property color color: target    // follows it; fades if the status changes while the border is lit
    property real strength: 0

    Behavior on color {
        enabled: root.strength > 0

        ColorAnimation { duration: 200 }
    }

    function statusColor() {
        switch (Switcher.state) {
        case Switcher.Ready: return Theme.accent
        case Switcher.Failed: return Theme.error
        case Switcher.Idle: return Theme.windowEdge
        default: return Theme.busy
        }
    }

    function mix(from, to, amount) {
        return Qt.rgba(from.r + (to.r - from.r) * amount,
                       from.g + (to.g - from.g) * amount,
                       from.b + (to.b - from.b) * amount, 1)
    }

    Component.onCompleted: target = statusColor()

    Connections {
        target: Switcher

        // Also sent when only the message changes, such as every half second while loading.
        function onChanged() {
            const next = root.statusColor()
            if (Qt.colorEqual(next, root.target))
                return
            root.target = next
            flash.stop()
            light.stop()
            fade.stop()
            if (Switcher.state === Switcher.Loading || Switcher.state === Switcher.Ejecting)
                light.start()
            else if (Switcher.state === Switcher.Idle)
                fade.start()
            else
                flash.start()
        }
    }

    // All start from the current strength, so a change in between doesn't make the color jump.
    NumberAnimation { id: light; target: root; property: "strength"; to: 1; duration: 400; easing.type: Easing.InOutExpo }
    NumberAnimation { id: fade; target: root; property: "strength"; to: 0; duration: 600; easing.type: Easing.InOutExpo }

    // 1 second.
    SequentialAnimation {
        id: flash

        NumberAnimation { target: root; property: "strength"; to: 1; duration: 400; easing.type: Easing.InOutExpo }
        NumberAnimation { target: root; property: "strength"; to: 0; duration: 600; easing.type: Easing.InOutExpo }
    }
}

import QtQuick
import ModelSwitcher

// Flashes the window's border once when the status changes: yellow when a model starts loading or ejecting,
// green when it is ready, red when it failed and silver when it is ejected. It draws nothing itself:
// Windows draws the border, and main.cpp gives it the frameColor.
Item {
    id: root

    readonly property color frameColor: mix(Theme.windowEdge, color, strength)

    property color target           // color of the current status
    property color color: target    // follows it; fades if the status changes during a flash
    property real strength: 0

    Behavior on color {
        enabled: root.strength > 0

        ColorAnimation { duration: 200 }
    }

    function statusColor() {
        switch (Switcher.state) {
        case Switcher.Ready: return Theme.accent
        case Switcher.Failed: return Theme.error
        case Switcher.Idle: return Theme.lastUsed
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
            flash.restart()
        }
    }

    // 1 second. It starts from the current strength, so a second change doesn't make it jump.
    SequentialAnimation {
        id: flash

        NumberAnimation { target: root; property: "strength"; to: 1; duration: 400; easing.type: Easing.InOutExpo }
        NumberAnimation { target: root; property: "strength"; to: 0; duration: 600; easing.type: Easing.InOutExpo }
    }
}

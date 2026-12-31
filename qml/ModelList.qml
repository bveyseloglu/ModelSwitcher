import QtQuick
import QtQuick.Controls.Basic
import ModelSwitcher

// The rows of the models, or a text if there are none. Closed, it shows only the current one. A list longer than maxRows scrolls when it is open.
Item {
    id: root

    property int currentModel: 0
    property bool expanded: false
    property real expansion: 0          // follows expanded: 0 is closed, 1 is open
    property int maxRows: 5

    readonly property int count: Switcher.models.length
    readonly property int maxOffset: Math.max(0, count - maxRows) * Theme.rowHeight
    readonly property bool scrollable: maxOffset > 0 && expansion === 1

    property real target: 0             // where the wheel or the bar has scrolled to
    property real offset: target        // follows it smoothly
    readonly property real scroll: offset * expansion  // closing brings the current row to the top

    signal ejectRequested()

    function scrollTo(y) {
        target = Math.max(0, Math.min(maxOffset, y))
    }

    // Scrolls no further than needed.
    function showRow(row) {
        scrollTo(Math.max((row + 1 - maxRows) * Theme.rowHeight, Math.min(row * Theme.rowHeight, target)))
    }

    implicitHeight: count > 0 ? Theme.rowHeight * (1 + (Math.min(count, maxRows) - 1) * expansion) : Theme.rowHeight
    clip: maxOffset > 0

    Behavior on offset {
        enabled: root.scrollable && !bar.pressed

        SmoothedAnimation { velocity: -1; duration: 250 }
    }

    onExpandedChanged: {
        if (expanded && expansion === 0) {
            target = 0
            showRow(currentModel)
        }
    }
    onScrollableChanged: if (scrollable) barTimer.restart()     // shows that there is more
    onOffsetChanged: if (scrollable) barTimer.restart()

    // Keeps the button visible that the Tab key moves to.
    Connections {
        target: root.Window.window

        function onActiveFocusItemChanged() {
            const item = root.Window.activeFocusItem
            if (!root.scrollable || !(item instanceof ConfigButton) || !item.visualFocus)
                return
            root.showRow(Math.floor(item.mapToItem(rows, 0, item.height / 2).y / Theme.rowHeight))
        }
    }

    // One row per notch.
    WheelHandler {
        enabled: root.scrollable
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => root.scrollTo(root.target - event.angleDelta.y / 120 * Theme.rowHeight)
    }

    Label {
        anchors.centerIn: parent
        visible: root.count === 0
        text: qsTr("No models available")
        font.pixelSize: 12
        color: Theme.dim
    }

    // Not a layout: it would round the height of each row, and the animation would jump.
    Column {
        id: rows

        y: -root.scroll
        width: parent.width

        Repeater {
            model: Switcher.models

            ModelRow {
                width: rows.width
                open: index === root.currentModel ? 1 : root.expansion
                // Not on the top row, where the line of the heading is.
                lineOpacity: root.expansion * Math.max(0, Math.min(1, y - root.scroll))
                onEjectRequested: root.ejectRequested()
            }
        }
    }

    // In the margin right of the buttons. Appears while scrolling and under the mouse.
    ScrollBar {
        id: bar

        anchors { right: parent.right; top: parent.top; bottom: parent.bottom; topMargin: 2; bottomMargin: 2 }
        width: 8
        padding: 2
        orientation: Qt.Vertical
        visible: root.scrollable
        size: root.maxRows / Math.max(root.maxRows, root.count)
        position: root.offset / (Math.max(1, root.count) * Theme.rowHeight)
        onPositionChanged: if (pressed) root.scrollTo(position * root.count * Theme.rowHeight)

        contentItem: Rectangle {
            radius: 2
            color: bar.pressed || bar.hovered ? Theme.text : Theme.dim
            opacity: bar.pressed || bar.hovered || barTimer.running ? 0.8 : 0

            Behavior on opacity { NumberAnimation { duration: 200 } }
        }
        background: null

        Timer {
            id: barTimer

            interval: 1000
        }
    }
}

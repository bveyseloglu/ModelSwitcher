import QtQuick

// Background panel: flat, and fades to glass while the mouse is over it.
// The glass is fainter than that of the buttons, so that they stand out on it.
Glass {
    // Clear white and black instead of "transparent", so that only the strength fades.
    sheenStart: hover.hovered ? Theme.panelGlassStart : "#00ffffff"
    sheenEnd: hover.hovered ? Theme.panelGlassEnd : "#00ffffff"
    edge: hover.hovered ? Theme.panelEdge : Theme.panelEdgeOff
    highlight: hover.hovered ? 0.09 : 0
    lowerEdge: hover.hovered ? "#2e000000" : "#00000000"
    shadow: hover.hovered ? "#38000000" : "#00000000"
    fadeTime: 300

    HoverHandler {
        id: hover
    }
}

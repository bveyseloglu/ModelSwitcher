import QtQuick

// Background panel: the same glass as the buttons, but fainter so that they stand out on it.
Glass {
    sheenStart: Theme.panelGlassStart
    sheenEnd: Theme.panelGlassEnd
    edge: Theme.panelEdge
    highlight: 0.09
    shadow: "#38000000"
}

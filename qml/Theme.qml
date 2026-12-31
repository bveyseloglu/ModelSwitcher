pragma Singleton
import QtQuick

QtObject {
    readonly property color window: "#16181d"
    readonly property color windowEdge: "#3a404d"
    readonly property color panel: "#1e2128"
    readonly property color dialog: "#232833"
    readonly property color dimmer: "#99090b10"
    readonly property color glassStart: "#1affffff"
    readonly property color glassEnd: "#09ffffff"
    readonly property color glassEdge: "#3dbedcff"
    readonly property color glassEdgeOff: "#1cbedcff"
    readonly property color panelGlassStart: "#0fffffff"
    readonly property color panelGlassEnd: "#03ffffff"
    readonly property color panelEdge: "#24bedcff"
    readonly property color panelEdgeOff: "#15bedcff"  // looks like line; same tint as panelEdge, or the fade between them flashes
    readonly property color line: "#2c303a"
    readonly property color text: "#e8eaed"
    readonly property color dim: "#969dab"
    readonly property color accent: "#3ddc97"
    readonly property color accentText: "#0c2418"
    readonly property color accentEdge: "#99d2fff0"
    readonly property color accentGlow: "#503ddc97"
    readonly property color busy: "#f2b84b"
    readonly property color lastUsed: "#a9b1bf"
    readonly property color error: "#ff7b72"
    readonly property int columnWidth: 60
}

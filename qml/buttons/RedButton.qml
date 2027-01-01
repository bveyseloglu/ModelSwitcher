import QtQuick
import ModelSwitcher

// Red text on glass with a hint of red.
GlassButton {
    textColor: Theme.error
    font.weight: Font.DemiBold
    edge: Qt.alpha(Theme.error, 0.4)

    glass.sheenStart: enabled ? Qt.alpha(Theme.error, lit ? 0.26 : 0.15) : "#12ffffff"
    glass.sheenEnd: enabled ? Qt.alpha(Theme.error, lit ? 0.12 : 0.05) : "#06ffffff"
}

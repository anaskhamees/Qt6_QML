pragma Singleton
import QtQuick

// Shared look of the app: scale factor, sizes, colours and icon paths.
// One instance for the whole app (QT_QML_SINGLETON_TYPE in CMakeLists.txt).
QtObject {
    // Everything is designed for an 800x480 window. Main.qml keeps this
    // in sync with the real window size, so the UI scales in both directions.
    property real scaleFactor: 1
    function dp(value) { return Math.round(value * scaleFactor) }

    // Icons live in icons/, one folder above this file. A relative path like
    // "icons/play.svg" would resolve from the file that uses it, so build the
    // full path here once.
    function icon(name) { return Qt.resolvedUrl("../icons/" + name + ".svg") }

    // Right-align text that contains Arabic, left-align the rest.
    // Use it on a title AND its subtitle so both lines line up on the same side.
    function alignFor(text) {
        return /[\u0600-\u06FF]/.test(text) ? Text.AlignRight : Text.AlignLeft
    }

    // sizes
    readonly property real iconSize:     dp(160)
    readonly property real buttonSize:   dp(48)
    readonly property real muteIconSize: dp(32)
    readonly property real listFontSize: Math.max(dp(16), 12)

    // colours
    readonly property color background:      "#0f172a"
    readonly property color popupBackground: "#1e293b"
    readonly property color text:            "white"
    readonly property color accent:          "cyan"
    readonly property color warning:         "orange"
    readonly property color error:           "#b91c1c"
}

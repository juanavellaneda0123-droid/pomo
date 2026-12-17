import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QtQuick.Shapes

ApplicationWindow {
    id: win
    width: 680
    height: 660
    minimumWidth: 560
    minimumHeight: 620
    visible: true
    title: "Pomo"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    readonly property int focusMode: 0
    readonly property int shortBreakMode: 1
    readonly property int longBreakMode: 2
    readonly property color accentInk: inkFor(theme.accent)
    property bool helpVisible: false
    property bool quitDialogVisible: false
    property bool resumeAfterQuitDialog: false
    property bool confirmedQuit: false

    function inkFor(c) {
        return Math.max(c.r, c.g, c.b) < 0.5 ? Qt.lighter(c, 2.0) : c
    }

    function modeName(mode) {
        translator.language
        switch (mode) {
        case 0: return qsTr("Focus")
        case 1: return qsTr("Short break")
        default: return qsTr("Long break")
        }
    }

    function modeMinutes(mode) {
        switch (mode) {
        case 0: return backend.focusMinutes
        case 1: return backend.shortBreakMinutes
        default: return backend.longBreakMinutes
        }
    }

    function formatNumber(value) {
        translator.language
        return Number(value).toLocaleString(Qt.locale(), 'f', 0)
    }

    function pad2(value) {
        const zero = formatNumber(0)
        const text = formatNumber(value)
        return text.length < 2 ? zero + text : text
    }

    function clockText(ms) {
        translator.language
        const seconds = Math.max(0, Math.ceil(ms / 1000))
        return pad2(Math.floor(seconds / 60)) + ":" + pad2(seconds % 60)
    }

    function noticeText() {
        translator.language
        switch (backend.noticeKey) {
        case "focusComplete": return qsTr("Focus complete — take a break.")
        case "breakComplete": return qsTr("Break over — ready to focus.")
        case "notifyUnavailable": return qsTr("System notifications are unavailable.")
        case "stateSaveFailed": return qsTr("Could not save settings.")
        case "stateLoadFailed": return qsTr("Saved settings could not be read — using defaults.")
        case "lengthChanged": return qsTr("%1 set to %2 min").arg(modeName(backend.mode)).arg(formatNumber(modeMinutes(backend.mode)))
        default: return ""
        }
    }

    function primaryLabel() {
        translator.language
        if (backend.running) return qsTr("Pause")
        if (backend.remaining < backend.total) return qsTr("Resume")
        return qsTr("Start")
    }

    function requestQuit() {
        if (!backend.sessionActive) {
            confirmedQuit = true
            Qt.quit()
            return
        }
        resumeAfterQuitDialog = backend.running
        if (backend.running)
            backend.startPause()
        quitDialogVisible = true
    }

    function cancelQuit() {
        quitDialogVisible = false
        if (resumeAfterQuitDialog) {
            resumeAfterQuitDialog = false
            backend.startPause()
        }
    }

    function confirmQuit() {
        confirmedQuit = true
        Qt.quit()
    }

    onClosing: function(close) {
        if (backend.sessionActive && !confirmedQuit) {
            close.accepted = false
            requestQuit()
        }
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !quitDialogVisible; onActivated: helpVisible = !helpVisible }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: {
        if (quitDialogVisible) cancelQuit()
        else if (helpVisible) helpVisible = false
        else backend.dismissNotice()
    } }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: {
        if (quitDialogVisible) confirmQuit()
        else {
            helpVisible = false
            requestQuit()
        }
    } }
    Shortcut { sequence: "Return"; context: Qt.ApplicationShortcut; enabled: quitDialogVisible; onActivated: cancelQuit() }
    Shortcut { sequence: "Enter"; context: Qt.ApplicationShortcut; enabled: quitDialogVisible; onActivated: cancelQuit() }

    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.startPause() }
    Shortcut { sequence: "R"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.reset() }
    Shortcut { sequence: "S"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.skip() }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.setMode(focusMode) }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.setMode(shortBreakMode) }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.setMode(longBreakMode) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.adjustMinutes(1) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible; onActivated: backend.adjustMinutes(-1) }
    Shortcut { sequences: [StandardKey.Undo]; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible && backend.canUndo; onActivated: backend.undo() }
    Shortcut { sequences: [StandardKey.Redo]; context: Qt.ApplicationShortcut; enabled: !helpVisible && !quitDialogVisible && backend.canRedo; onActivated: backend.redo() }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        Canvas {
            id: halo
            width: 620
            height: 620
            anchors.horizontalCenter: parent.horizontalCenter
            y: ring.y + ring.height / 2 - height / 2
            property color tint: theme.accent
            opacity: backend.running ? 1 : 0.6
            Behavior on opacity { NumberAnimation { duration: 350; easing.type: Easing.OutCubic } }
            onTintChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                const g = ctx.createRadialGradient(width / 2, height / 2, 30, width / 2, height / 2, width / 2)
                g.addColorStop(0, Qt.rgba(tint.r, tint.g, tint.b, 0.11))
                g.addColorStop(0.55, Qt.rgba(tint.r, tint.g, tint.b, 0.035))
                g.addColorStop(1, Qt.rgba(tint.r, tint.g, tint.b, 0))
                ctx.fillStyle = g
                ctx.fillRect(0, 0, width, height)
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.leftMargin: 32
            anchors.rightMargin: 32
            anchors.topMargin: 26
            anchors.bottomMargin: 24
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                Rectangle {
                    width: 9
                    height: 9
                    radius: 4.5
                    color: win.accentInk
                    Layout.alignment: Qt.AlignVCenter
                }
                Text {
                    text: "POMO"
                    color: "#f1f1f4"
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    font.letterSpacing: 3
                    Layout.alignment: Qt.AlignVCenter
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: qsTr("%n sessions today", "", backend.completedFocus)
                    color: "#a6a6b0"
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    Layout.alignment: Qt.AlignVCenter
                }
            }

            Item {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 20
                Layout.preferredWidth: Math.min(520, win.width - 64)
                Layout.preferredHeight: 38

                Row {
                    id: modeRow
                    anchors.fill: parent
                    spacing: 8

                    ModeChip {
                        width: (modeRow.width - 16) / 3
                        height: modeRow.height
                        label: { translator.language; return win.modeName(win.focusMode) }
                        active: backend.mode === win.focusMode
                        onClicked: backend.setMode(win.focusMode)
                    }
                    ModeChip {
                        width: (modeRow.width - 16) / 3
                        height: modeRow.height
                        label: { translator.language; return win.modeName(win.shortBreakMode) }
                        active: backend.mode === win.shortBreakMode
                        onClicked: backend.setMode(win.shortBreakMode)
                    }
                    ModeChip {
                        width: (modeRow.width - 16) / 3
                        height: modeRow.height
                        label: { translator.language; return win.modeName(win.longBreakMode) }
                        active: backend.mode === win.longBreakMode
                        onClicked: backend.setMode(win.longBreakMode)
                    }
                }
            }

            Item {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 18
                Layout.preferredWidth: 316
                Layout.preferredHeight: 316

                Shape {
                    id: ring
                    anchors.fill: parent
                    antialiasing: true
                    transformOrigin: Item.Center
                    scale: 1
                    property real progress: backend.total > 0 ? backend.remaining / backend.total : 0
                    property real smoothProgress: progress
                    Behavior on smoothProgress { NumberAnimation { duration: 180; easing.type: Easing.Linear } }

                    ShapePath {
                        strokeWidth: 14
                        strokeColor: Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.16)
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathAngleArc {
                            centerX: ring.width / 2
                            centerY: ring.height / 2
                            radiusX: ring.width / 2 - 11
                            radiusY: ring.width / 2 - 11
                            startAngle: -90
                            sweepAngle: 360
                        }
                    }
                    ShapePath {
                        strokeWidth: 14
                        strokeColor: win.accentInk
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathAngleArc {
                            centerX: ring.width / 2
                            centerY: ring.height / 2
                            radiusX: ring.width / 2 - 11
                            radiusY: ring.width / 2 - 11
                            startAngle: -90
                            sweepAngle: 360 * ring.smoothProgress
                        }
                    }
                }

                Column {
                    anchors.centerIn: parent
                    spacing: 0

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: { translator.language; return win.modeName(backend.mode) }
                        color: win.accentInk
                        font.pixelSize: 13
                        font.weight: Font.Bold
                        font.letterSpacing: 2.2
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: { translator.language; return win.clockText(backend.remaining) }
                        color: "#f5f5f7"
                        font.family: "JetBrainsMono Nerd Font"
                        font.pixelSize: 72
                        font.weight: Font.Bold
                        font.letterSpacing: -1
                    }
                }
            }

            Row {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 14
                spacing: 9

                Repeater {
                    model: backend.roundsBeforeLongBreak

                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        readonly property bool done: index < backend.round
                        readonly property bool current: backend.mode === win.focusMode && index === backend.round
                        color: done ? win.accentInk : "transparent"
                        border.width: done ? 0 : 1.5
                        border.color: current ? win.accentInk : "#3b3b45"
                        Behavior on color { ColorAnimation { duration: 180 } }
                        Behavior on border.color { ColorAnimation { duration: 180 } }
                    }
                }
            }

            Row {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 22
                spacing: 12

                PillButton {
                    width: 112
                    height: 48
                    enabled: backend.sessionActive
                    label: { translator.language; return qsTr("Reset") }
                    onClicked: backend.reset()
                }
                PillButton {
                    width: 184
                    height: 48
                    variant: "primary"
                    label: { translator.language; return win.primaryLabel() }
                    onClicked: backend.startPause()
                }
                PillButton {
                    width: 112
                    height: 48
                    label: { translator.language; return qsTr("Skip") }
                    onClicked: backend.skip()
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.topMargin: 10
                Layout.preferredHeight: 26
                opacity: backend.noticeKey !== "" ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: 160 } }

                Text {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, 560)
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    text: { translator.language; return win.noticeText() }
                    color: backend.noticeIsWarning ? "#ff9f6b" : "#c9c9d2"
                    font.pixelSize: 13
                    font.weight: Font.Medium
                }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 6

                KeyCap { label: "Space" }
                Text {
                    text: { translator.language; return qsTr("start or pause") }
                    color: "#7c7c87"
                    font.pixelSize: 12
                }
                Item { Layout.preferredWidth: 8 }
                KeyCap { label: "↑ / ↓" }
                Text {
                    text: { translator.language; return qsTr("length") }
                    color: "#7c7c87"
                    font.pixelSize: 12
                }
                Item { Layout.preferredWidth: 8 }
                KeyCap { label: "?" }
                Text {
                    text: { translator.language; return qsTr("shortcuts") }
                    color: "#7c7c87"
                    font.pixelSize: 12
                }
                Item { Layout.preferredWidth: 8 }
                KeyCap { label: "Q" }
                Text {
                    text: { translator.language; return qsTr("quit") }
                    color: "#7c7c87"
                    font.pixelSize: 12
                }
            }
        }

        SequentialAnimation {
            id: pulse
            NumberAnimation { target: ring; property: "scale"; to: 1.03; duration: 130; easing.type: Easing.OutQuad }
            NumberAnimation { target: ring; property: "scale"; to: 1.0; duration: 280; easing.type: Easing.OutCubic }
        }

        Connections {
            target: backend
            function onCompleted() { pulse.restart() }
        }

        HelpPanel {
            id: helpPanel
            anchors.fill: parent
            visible: win.helpVisible
            onClosed: win.helpVisible = false
        }

        QuitDialog {
            id: quitDialog
            anchors.fill: parent
            visible: win.quitDialogVisible
            onCancelled: win.cancelQuit()
            onConfirmed: win.confirmQuit()
        }
    }
}

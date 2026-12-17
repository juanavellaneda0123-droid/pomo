import QtQuick
import QtQuick.Layouts

Item {
    id: overlay
    visible: false
    z: 100
    signal closed()

    readonly property var shortcuts: {
        translator.language
        return [
            { keys: "Space", text: qsTr("Start or pause") },
            { keys: "R", text: qsTr("Reset the current timer") },
            { keys: "S", text: qsTr("Skip to the next phase") },
            { keys: "↑ / ↓", text: qsTr("Lengthen or shorten this phase by a minute") },
            { keys: "1 / 2 / 3", text: qsTr("Focus, short break, or long break") },
            { keys: "Ctrl + Z", text: qsTr("Undo") },
            { keys: "Ctrl + Shift + Z", text: qsTr("Redo") },
            { keys: "?", text: qsTr("Show or hide shortcuts") },
            { keys: "Q", text: qsTr("Quit") }
        ]
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.72)
    }

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.closed()
    }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width - 56, 520)
        height: layout.implicitHeight + 56
        radius: theme.radius
        color: "#17171b"
        border.width: 1
        border.color: "#303039"

        MouseArea {
            anchors.fill: parent
        }

        ColumnLayout {
            id: layout
            anchors.fill: parent
            anchors.margins: 28
            spacing: 12

            Text {
                Layout.fillWidth: true
                text: qsTr("Keyboard shortcuts")
                color: "#f4f4f6"
                font.pixelSize: 20
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                Layout.topMargin: -6
                text: qsTr("Press Esc or ? to close")
                color: "#8c8c97"
                font.pixelSize: 12
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 2
                Layout.bottomMargin: 2
                height: 1
                color: "#2a2a32"
            }

            Repeater {
                model: overlay.shortcuts
                delegate: RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 16

                    Item {
                        Layout.preferredWidth: 144
                        Layout.fillHeight: true
                        Layout.minimumHeight: 24
                        KeyCap {
                            anchors.left: parent.left
                            anchors.verticalCenter: parent.verticalCenter
                            label: modelData.keys
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: modelData.text
                        color: "#d8d8de"
                        font.pixelSize: 14
                        wrapMode: Text.WordWrap
                        lineHeight: 1.15
                    }
                }
            }
        }
    }
}

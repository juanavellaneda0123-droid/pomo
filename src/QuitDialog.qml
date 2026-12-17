import QtQuick
import QtQuick.Layouts

Item {
    id: overlay
    visible: false
    z: 110
    signal cancelled()
    signal confirmed()

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.72)
    }

    MouseArea {
        anchors.fill: parent
        onClicked: overlay.cancelled()
    }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: Math.min(parent.width - 56, 460)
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
                text: qsTr("Quit Pomo?")
                color: "#f4f4f6"
                font.pixelSize: 20
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("A session is still in progress. Quitting now will discard it.")
                color: "#b6b6c0"
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                lineHeight: 1.2
            }
            RowLayout {
                Layout.alignment: Qt.AlignRight
                Layout.topMargin: 8
                spacing: 10

                PillButton {
                    label: qsTr("Keep going")
                    variant: "primary"
                    onClicked: overlay.cancelled()
                }
                PillButton {
                    label: qsTr("Quit")
                    onClicked: overlay.confirmed()
                }
            }
        }
    }
}

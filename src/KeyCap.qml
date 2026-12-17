import QtQuick

Rectangle {
    id: cap
    property string label: ""

    implicitWidth: Math.max(28, labelText.implicitWidth + 16)
    implicitHeight: 24
    radius: Math.min(4, theme.radius)
    color: "#1b1b20"
    border.width: 1
    border.color: "#34343c"

    Text {
        id: labelText
        anchors.centerIn: parent
        text: cap.label
        color: "#c9c9d1"
        font.pixelSize: 11
        font.weight: Font.DemiBold
    }
}

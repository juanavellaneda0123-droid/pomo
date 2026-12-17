import QtQuick

Rectangle {
    id: chip
    property string label: ""
    property bool active: false
    signal clicked()

    implicitHeight: 38
    radius: theme.radius
    scale: mouse.pressed ? 0.98 : 1

    color: active ? theme.accent : (mouse.containsMouse ? "#1f1f25" : "transparent")
    border.width: active ? 0 : 1
    border.color: mouse.containsMouse ? "#4a4a55" : "#2c2c34"

    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }
    Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutQuad } }

    Text {
        anchors.centerIn: parent
        width: parent.width - 20
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: chip.label
        color: chip.active ? theme.accentForeground : "#b9b9c2"
        font.pixelSize: 13
        font.weight: Font.DemiBold
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: chip.clicked()
    }

    Accessible.role: Accessible.RadioButton
    Accessible.name: chip.label
    Accessible.checkable: true
    Accessible.checked: chip.active
    Accessible.onPressAction: chip.clicked()
}

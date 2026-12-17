import QtQuick

Rectangle {
    id: button
    property string label: ""
    property string variant: "secondary"
    signal clicked()

    implicitWidth: variant === "primary" ? 184 : 112
    implicitHeight: 48
    radius: theme.radius
    opacity: enabled ? 1 : 0.38
    scale: mouse.pressed && enabled ? 0.98 : 1

    color: {
        if (variant === "primary") {
            if (mouse.pressed && enabled)
                return Qt.darker(theme.accent, 1.15)
            return mouse.containsMouse && enabled ? Qt.lighter(theme.accent, 1.08) : theme.accent
        }
        if (mouse.pressed && enabled)
            return "#141418"
        return mouse.containsMouse && enabled ? "#24242b" : "#1a1a1f"
    }
    border.width: variant === "primary" ? 0 : 1
    border.color: mouse.containsMouse && enabled ? Qt.rgba(theme.accent.r, theme.accent.g, theme.accent.b, 0.65) : "#303039"

    Behavior on scale { NumberAnimation { duration: 90; easing.type: Easing.OutQuad } }
    Behavior on color { ColorAnimation { duration: 120 } }
    Behavior on border.color { ColorAnimation { duration: 120 } }

    Text {
        id: labelText
        anchors.centerIn: parent
        width: parent.width - 24
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        text: button.label
        color: button.variant === "primary" ? theme.accentForeground : "#ececf0"
        font.pixelSize: 15
        font.weight: Font.DemiBold
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        enabled: button.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: button.clicked()
    }

    Accessible.role: Accessible.Button
    Accessible.name: button.label
    Accessible.onPressAction: if (button.enabled) button.clicked()
}

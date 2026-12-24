import QtQuick 2.0

Rectangle {
    id: button
    property string label
    property url icon
    property bool active: false
    signal clicked()

    width: 184
    height: 170
    radius: 14
    color: !enabled ? "#102337" : touch.pressed ? "#1e536e" : "#102e48"
    border.width: 2
    border.color: active || touch.pressed ? "#36d6eb" : enabled ? "#365c76" : "#23394d"

    Image {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 18
        source: button.icon
        opacity: button.enabled ? 1 : 0.32
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.top
        anchors.verticalCenterOffset: 126
        text: button.label
        font.family: "VolvoSansGlobal Medium"
        font.pixelSize: 28
        color: button.enabled ? "#ffffff" : "#728495"
    }
    MouseArea {
        id: touch
        anchors.fill: parent
        onClicked: button.clicked()
    }
}

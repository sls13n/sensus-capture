import QtQuick 2.0

Item {
    id: scene

    Item {
        // The CE viewport starts at the lower left of the display.
        // Convert the shell's screen coordinates to Qt Quick coordinates.
        x: Viewer.renderX
        y: Viewer.renderY - (surfaceHeight - scene.height)
        width: Viewer.renderWidth
        height: Viewer.renderHeight

        Row {
            id: actions
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -22
            spacing: 22

            ActionButton {
                label: storage.capturing ? "Cancel" : "Capture"
                icon: "qrc:/icons/capture.png"
                active: storage.capturing
                enabled: !storage.busy || (storage.capturing && !storage.stopping)
                onClicked: storage.capture()
            }
            ActionButton {
                label: "Copy"
                icon: "qrc:/icons/copy.png"
                enabled: storage.usbConnected && !storage.busy
                onClicked: storage.copy()
            }
            ActionButton {
                label: "Delete"
                icon: "qrc:/icons/delete.png"
                enabled: storage.hasCapture && !storage.busy
                onClicked: storage.remove()
            }
        }

        Text {
            id: status
            anchors.top: actions.bottom
            anchors.topMargin: 36
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 44
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            text: storage.status + (storage.progress >= 0 ? "   " + Math.floor(storage.progress / 10) + "%" : "")
            font.family: "VolvoSansGlobal Light"
            font.pixelSize: 26
            color: "#e5f1fc"
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: status.bottom
            anchors.topMargin: 18
            width: actions.width
            height: 8
            radius: 4
            visible: storage.progress >= 0
            color: "#29425a"
            Rectangle {
                width: parent.width * Math.max(0, storage.progress) / 1000
                height: parent.height
                radius: 4
                color: "#36d6eb"
            }
        }
    }
}

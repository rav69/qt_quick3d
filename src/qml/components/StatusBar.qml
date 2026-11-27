// ============================================================
// src/qml/components/StatusBar.qml
// ============================================================

import QtQuick 2.15
import ThemeModule 1.0

Rectangle {
    id: root
    height: parent ? parent.height : 30
    color: "transparent"

    property string currentTime: Qt.formatTime(new Date(), "hh:mm:ss")

    Timer {
        interval: 1000
        running: true
        repeat: true
        triggeredOnStart: true
        onTriggered: root.currentTime = Qt.formatTime(new Date(), "hh:mm:ss")
    }

    Row {
        anchors.centerIn: parent
        spacing: parent.width * .03

        StatusIndicator {
            indicatorColor: grpcClient.connected ? "lightgreen" : "red"
            indicatorSize: root.height * .8
            anchors.verticalCenter: parent.verticalCenter
        }

        Text {
            text: "СИСТЕМА: " + (grpcClient.connected ? "ОНЛАЙН" : "ОФФЛАЙН")
            color: grpcClient.connected ? "#7CB342" : "#E74C3C"
            font { family: Theme.fontFamily; pixelSize: 11; bold: true }
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: "ПОТЕРЯ СИГНАЛА: " + (grpcClient.connected ? "НЕТ" : "ДА")
            color: grpcClient.connected ? "#7CB342" : "#E74C3C"
            font { family: Theme.fontFamily; pixelSize: 11; bold: true }
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: "ВРЕМЯ: " + root.currentTime
            color: Theme.textHighlight
            font { family: Theme.fontFamily; pixelSize: 11; bold: true }
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}

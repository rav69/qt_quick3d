// ============================================================
// src/qml/components/ModelCard.qml
// ============================================================

import QtQuick 2.15
import QtGraphicalEffects 1.15

import ThemeModule 1.0

import ".." as Components

Item {
    id: root

    property string modelText: ""
    property string modelName: ""
//    property string modelType: ""
    property real modelScale: 1.0
    property vector3d cameraPosition: Qt.vector3d(0, 25, 150)
    property int rotationDuration: 8000
    property real widthVal: parent.width / 2
    property real heightVal: parent.width / 2

    signal openSettingsSource()

    // Заголовок модели
    Text {
        anchors.bottom: card.top
        anchors.bottomMargin: parent.height * .03
        anchors.horizontalCenter: parent.horizontalCenter

//        text: root.modelName
        text: root.modelText
        color: Theme.textHighlight
        font {
            pixelSize: Theme.titleFontSize
//            bold: true
            capitalization: Font.AllUppercase
            letterSpacing: Theme.letterSpacing
        }

        layer.enabled: false
        layer.effect: Glow {
            radius: 4
            samples: 12
            color: Theme.accentColor
            transparentBorder: true
            opacity: 0.6
        }
    }

    // Карточка с 3D моделью
    Rectangle {
        id: card
        width: root.widthVal
        height: root.heightVal
        anchors.centerIn: parent
        color: Theme.cardColor
        radius: Theme.cartRadius
        border.width: Theme.cartBorderWidth
        border.color: Theme.cartBorderColor

        // Тактические скобки
        TacticalCorners {
            anchors.fill: parent
            cornerSize: Theme.cornerMarkSize //25
            cornerThickness: Theme.cornerMarkThick //3
            cornerColor: Theme.accentColor
        }

        ModelViewer {
            anchors.fill: parent
            anchors.margins: 10
//            modelName: root.modelType
            modelName: root.modelName
            modelScale: root.modelScale
            rotationDuration: root.rotationDuration
            cameraPosition: root.cameraPosition
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: openSettingsSource()
        }
    }

    // Статус-бар
    Text {
        visible: false
        anchors.top: card.bottom
        anchors.topMargin: 15
        anchors.horizontalCenter: parent.horizontalCenter

        text: "Состояние: ГОТОВ" +
              "  |  Уровень: ПОДЧИНЕННЫЙ" +
              "  |  Оргштатка: ЗРБР"
        color: Theme.accentDim
        font {
            family: Theme.fontFamily
            pixelSize: 14
            letterSpacing: 1.2
            bold: true
        }
    }
}

//import QtQuick 2.15

//Item {
//    id: root

//    property string modelName: ""
//    property real modelScale: 1.0
//    property vector3d cameraPosition: Qt.vector3d(0, 25, 150)
//    property int rotationDuration: 8000
//    property string modelName: ""

//    // Ссылка на тему (проксируется сверху)
//    property QtObject theme: Theme { }

//    // Карточка с 3D моделью
//    Rectangle {
//        id: card
//        width: parent.width / 1.5
//        height: parent.height / 2
//        anchors.centerIn: parent
//        color: theme.cartColor
//        radius: theme.cartRadius
//        border.width: theme.cartBorderWidth
//        border.color: theme.cartBorderColor

//        ModelViewer {
//            anchors.fill: parent
//            modelName: root.modelName
//            modelScale: root.modelScale
//            rotationDuration: root.rotationDuration
//            cameraPosition: root.cameraPosition
//        }
//    }

//    // Заголовок модели
//    Text {
//        anchors.bottom: card.top
//        anchors.bottomMargin: parent.height * 0.1
//        anchors.horizontalCenter: parent.horizontalCenter

//        text: root.modelName
//        color: theme.textColor
//        font.pixelSize: theme.textBaseFontSize
//        font.bold: true
//        font.letterSpacing: 1.5
//    }
//}

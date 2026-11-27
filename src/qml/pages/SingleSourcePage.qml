// ============================================================
// src/qml/pages/SingleSourcePage.qml
// ============================================================

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick3D 1.15
import QtGraphicalEffects 1.15

import ThemeModule 1.0

import "../components" as Components

Item {
    id: root

    property real coeffWidthLeftWindow: .95
    property real coeffHeightLeftSemiWindow: .9
    property real coeffSpacingLeftDownWindow: .025
    property real coeffFontButton: .21

    property string modelText: ""
    property string modelName: ""
    property real modelScale: 1.0
    property vector3d cameraPosition: Qt.vector3d(0, 25, 150)
    property int rotationDuration: 8000

    property string titleText: ""
    property var listModel: [""]
    property int initialIndex: 0
    property string selectedCategory: ""

    signal close()
//    signal getListCategories()

//    Component.onCompleted: {
//        console.log("SingleSourcePage init:")
//        console.log("  modelText:", root.modelText)
//        console.log("  modelName:", root.modelName)
//        console.log("  modelScale:", root.modelScale)
//        console.log("  titleText:", root.titleText)
//        console.log("  listModel:", root.listModel)
//    }

    Rectangle {
        id: background
        anchors.fill: parent
        anchors.bottomMargin: parent ? parent.height * 0.03 : 0
        color: Theme.bgColor


        // ─── ГЛАВНЫЙ КОНТЕЙНЕР (вертикально пополам) ──────────
        Row {
            anchors.fill: parent
            spacing: 0

            // ─── ЛЕВАЯ ПОЛОВИНА ──────────────────────────────────
            Rectangle {
                width: parent.width * .5
                height: parent.height
                color: "transparent"

                Column {
                    anchors.fill: parent
                    spacing: 0

                    // ─── ВЕРХНЯЯ ЧАСТЬ ЛЕВОЙ ПОЛОВИНЫ ────────────
                    Rectangle {
                        width: parent.width
                        height: parent.height * .5
                        color: "transparent"

                        Components.ModelCard {
                            id: leftModel
                            anchors.fill: parent
                            widthVal: parent.width * root.coeffWidthLeftWindow
                            heightVal: parent.height * root.coeffHeightLeftSemiWindow
                            modelText: root.modelText
                            modelName: root.modelName
                            modelScale: root.modelScale
                            cameraPosition: root.cameraPosition
                            rotationDuration: root.rotationDuration
                        }
                    }

                    // ─── НИЖНЯЯ ЧАСТЬ ЛЕВОЙ ПОЛОВИНЫ (КНОПКИ) ────────────────
                    Rectangle {
                        width: parent.width
                        height: parent.height * .5
                        color: "transparent"

                        GridLayout {
                            anchors.fill: parent
                            anchors.margins: parent.width * root.coeffSpacingLeftDownWindow
                            columns: 2
                            rowSpacing: parent.height * root.coeffSpacingLeftDownWindow * 2
                            columnSpacing: parent.height * root.coeffSpacingLeftDownWindow * 2

                            Repeater {
                                model: [
                                    { text: "КАТЕГОРИЯ", color: "#7CB342", action: "category" },
                                    { text: "ТИП ИСТОЧНИКА", color: "#D4A574", action: "sourceType" },
                                    { text: "ТИП АПД", color: "#D4A574", action: "apd" },
                                    { text: "КООРДИНАТЫ", color: "#7CB342", action: "coordinates" },
                                    { text: "БОЕГОТОВНОСТЬ", color: "#E74C3C", action: "readiness" },
                                    { text: "НАЗАД", color: "transparent", action: "back"}
                                ]

                                delegate: Components.TacticalButton {
                                    buttonText: modelData.text
                                    statusColor: modelData.color
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    Layout.columnSpan: modelData.span || 1
                                    buttonFontSize: height * root.coeffFontButton
                                    onClicked: {
                                        switch(modelData.action) {
                                            case "category":   grpcClient.sendGetListCategories(); break
                                            case "sourceType": grpcClient.sendGetListTypesByCategory(root.selectedCategory); break
                                            case "back":       root.close(); break
                                            default:           console.log("▶ " + modelData.text)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ─── ПРАВАЯ ПОЛОВИНА ──────────────────────────────────
            Rectangle {
                width: parent.width * .5
                height: parent.height
                color: "transparent"

                Rectangle {
                    id: infoCard
                    anchors.centerIn: parent
                    width: parent.width * root.coeffWidthLeftWindow
                    height: parent.height * root.coeffWidthLeftWindow
                    color: Theme.cardColor
                    border.color: Theme.accentDim
                    border.width: 1

                    // Тактические скобки по углам
                    Components.TacticalCorners {
                        anchors.fill: parent
                        cornerSize: Theme.cornerMarkSize
                        cornerThickness: Theme.cornerMarkThick
                        cornerColor: Theme.accentColor
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 0

                        // ── Шапка ──────────────────────────────
                        Text {
                            Layout.fillWidth: true
                            text: "ИНФОРМАЦИЯ"
                            color: Theme.textHighlight
                            horizontalAlignment: Text.AlignHCenter
                            font {
                                family: Theme.fontFamily
                                pixelSize: 22
                                bold: true
                                letterSpacing: 3
                                capitalization: Font.AllUppercase
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Layout.bottomMargin: 16
                            height: 2
                            color: Theme.accentColor
                            opacity: 0.6
                        }

                        // ── Список полей ───────────────────────
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 14

                            Repeater {
                                model: [
                                    { label: "Категория",        value: root.selectedCategory },
                                    { label: "Тип источника",     value: "" },
                                    { label: "Тип АПД",           value: "" },
                                    { label: "Координаты",        value: "" },
                                    { label: "Боеготовность",     value: "" },
                                    { label: "Второй уровень",    value: "" }
                                ]

                                delegate: Item {
                                    Layout.fillWidth: true
                                    implicitHeight: rowText.implicitHeight + 8

                                    Text {
                                        id: rowText
                                        width: parent.width
                                        text: "<font color='#9AA7B0'>" + modelData.label + ":</font>"
                                              + " <font color='" + Theme.textHighlight + "'><b>"
                                              + (modelData.value === "" ? "—" : modelData.value)
                                              + "</b></font>"
                                        textFormat: Text.RichText
                                        wrapMode: Text.Wrap
                                        horizontalAlignment: Text.AlignHCenter
                                        font {
                                            family: Theme.fontFamily
                                            pixelSize: 20
                                        }
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Components.OverlayListData {
        id: overlayListData
        anchors.fill: parent
        titleText: root.titleText
        listModel: root.listModel
        initialIndex: root.initialIndex

        onSelected: {
            console.log("Выбрано:", text)
            if (root.titleText === "КАТЕГОРИЯ")
                root.selectedCategory = text
        }
        onClosed: {
            // дополнительная логика при закрытии
        }
    }

    Connections {
        target: grpcClient
        function onListCategoriesReceived(filePaths) {
            root.titleText = "КАТЕГОРИЯ"
            root.listModel = filePaths
            root.initialIndex = 0
            overlayListData.visible = true
        }
//        function onListTypesReceived(filePaths) {
//            root.titleText = "ТИП ИСТОЧНИКА"
//            root.listModel = filePaths
//            root.initialIndex = 0
//            overlayListData.visible = true
//        }
    }
}

/*
*/

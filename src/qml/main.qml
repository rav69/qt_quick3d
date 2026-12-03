// ============================================================
// src/qml/main.qml
// ============================================================

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Window 2.15

import ThemeModule 1.0

import "pages" as Pages
import "components" as Components

ApplicationWindow {
    id: root
    visible: root.ready
    width: 960
    height: width * .625
    title: qsTr("Qt 5.15.2 GLB Model Loader")
    color: Theme.bgColor

    property bool ready: false
    property bool lastWorkMode: false   // последнее подтверждённое сервером состояние

    function openMenuItem(index, page) {
        switch(index) {
        case 0:
            root.updatePage(false)
            break
        case 1:
            root.pushPageGroup(page)
            break
        case 2:
            root.pushPageAlgo(page)
            break
        case 3:
            root.pushPageEmpty(page)
            break
        default:
            break
        }
    }

    // ─── UPDATE ──────────────────────────────────────────────
    function updatePage(connected) {
        if (!connected) {
            while (mainStack.depth > 1) {
                mainStack.pop()
            }
        }
    }

    // ─── GROUP ───────────────────────────────────────────────
    function pushPageGroup(url) {
        var state = mainStack.push(url)
        state.close.connect(close)
        state.loadFile.connect(loadFile)
        state.saveFile.connect(saveFile)
        state.deleteFile.connect(deleteFile)
        state.openSettingsSourceFromGroup.connect(openSettingsSourceFromGroup)
    }

    function loadFile() {
        grpcClient.sendGetGroupingFiles()
    }

    function saveFile() {
        grpcClient.sendGetGroupingFiles()
    }

    function deleteFile() {
        grpcClient.sendGetGroupingFiles()
    }

    function openSettingsSourceFromGroup(sourceData) {
//        console.log("openSettingsSourceFromGroup:")
//        console.log("  text:", sourceData.text)
//        console.log("  name:", sourceData.name)
//        console.log("  scale:", sourceData.scale)
//        console.log("  camera:", sourceData.camera)
//        console.log("  duration:", sourceData.duration)

        var state = mainStack.push("qrc:/qml/pages/SingleSourcePage.qml", {
            modelText: sourceData.text,
            modelName: sourceData.name,
            modelScale: sourceData.scale,
            cameraPosition: sourceData.camera,
            rotationDuration: sourceData.duration
        })
        state.close.connect(close)
    }

    // ─── ALGO ────────────────────────────────────────────────
    function pushPageAlgo(url) {
        var state = mainStack.push(url)
        state.close.connect(close)
    }

    // ─── EMPTY ───────────────────────────────────────────────
    function pushPageEmpty(url) {
        var state = mainStack.push(url)
        state.close.connect(close)
    }


    // ─── GENERAL FOO ─────────────────────────────────────────
    function close() {
        mainStack.pop()
    }

    Component.onCompleted: {
        console.log("ROOT completed, setting ready = true")
        root.ready = true

        grpcClient.connectionStatusChanged.connect(updatePage)
    }

    // ─── WORK MODE (sync с сервером через WatchState) ─────────
    Connections {
        target: grpcClient

        // Снимок состояния из WatchState (приходит сразу после подписки,
        // и при каждом изменении на сервере). UI меняется только отсюда.
        function onStateSnapshotReceived(workMode, version) {
            root.lastWorkMode = workMode
            workModeSwitch.checked = workMode
        }

        // Сервер подтвердил (или отклонил) команду смены режима.
        // Фактическое состояние всё равно придёт через WatchState.
        function onWorkModeSetResult(success, mode, message) {
            if (!success) {
                console.log("SetWorkMode failed:", message)
                // Откат к последнему подтверждённому сервером состоянию.
                workModeSwitch.checked = root.lastWorkMode
            }
        }
    }


    // ─── STACKVIEW (main content container) ──────────────────
    StackView {
        id: mainStack
        anchors.fill: parent

        // Начальная страница
        initialItem: initialPageComponent
    }

    Component {
        id: initialPageComponent
        Pages.MapPage {}
    }

    // ─── DRAWER (LEFT MENU) ──────────────────────────────────
    Drawer {
        id: menuDrawer
        width: root.width * .3
        height: root.height
        edge: Qt.LeftEdge
        modal: true
        dim: true
        closePolicy: Drawer.CloseOnPressOutsideParent

        background: Rectangle {
            color: Theme.bgColor
            border.color: Theme.accentDim
            border.width: 1
        }

        Column {
            anchors.fill: parent
            spacing: 0

            Column {
                id: menuItems
                width: menuDrawer.width
                spacing: 0

                Repeater {
                    model: [
                        { name: "Главный экран", page: "MapPage.qml" },
//                        { name: "Группировка", page: "SingleSourcePage.qml" },
                        { name: "Группировка", page: "GroupingPage.qml" },
//                        { name: "Группировка", page: "GroupingFirstPage.qml" },
                        { name: "Алгоритмы", page: "AlgorithmsPage.qml" },
                        { name: "Заглушка", page: "Empty.qml" }
                    ]

                    delegate: Item {
                        width: menuDrawer.width
                        height: 50

                        Rectangle {
                            anchors.fill: parent
                            color: mouseArea.containsMouse ? Theme.accentColor : "transparent"
                            opacity: mouseArea.containsMouse ? 0.2 : 0
                            Behavior on opacity { NumberAnimation { duration: 150 } }
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 20
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData.name
                            color: Theme.textColor
                            font {
                                family: Theme.fontFamily
                                pixelSize: 14
                                bold: true
                            }
                        }

                        MouseArea {
                            id: mouseArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                console.log("▶ Selected:", modelData.name)
                                menuDrawer.close()
//                                if (modelData.name === "Главный экран") updatePage(false)
//                                else root.pushPage("qrc:/qml/pages/" + modelData.page)
                                root.openMenuItem(index, "qrc:/qml/pages/" + modelData.page)
                            }
                        }

                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: 1
                            color: Theme.accentDim
                            opacity: 0.3
                        }
                    }
                }
            }

            Item {
                width: menuDrawer.width
                height: parent.height - menuItems.height - 51 - (workModeSwitch ? workModeSwitch.height : 50)
            }

            Components.WorkModeSwitch {
                id: workModeSwitch
                width: menuDrawer.width
                height: 50
                label: "Режим работы"
                onToggled: function(checked) {
                    grpcClient.sendSetWorkMode(checked)
                }
            }

            Rectangle {
                width: menuDrawer.width
                height: 1
                color: Theme.accentDim
                opacity: 0.5
            }

            Item {
                width: menuDrawer.width
                height: 50

                Rectangle {
                    anchors.fill: parent
                    color: mouseAreaClose.containsMouse ? Theme.warningColor : "transparent"
                    opacity: mouseAreaClose.containsMouse ? 0.2 : 0
                    Behavior on opacity { NumberAnimation { duration: 150 } }
                }

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 20
                    anchors.verticalCenter: parent.verticalCenter
                    text: "✕ СКРЫТЬ"
                    color: Theme.textHighlight
                    font {
                        family: Theme.fontFamily
                        pixelSize: 14
                        bold: true
                    }
                }

                MouseArea {
                    id: mouseAreaClose
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        console.log(mainStack.depth)
                        menuDrawer.close()
                    }
                }
            }
        }
    }

    // ─── MENU TOGGLE BUTTON ──────────────────────────────────
    Rectangle {
        id: menuButton
        visible: mainStack.depth === 1 && grpcClient.connected
        width: root.width * .04
        height: menuButton.width
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.bottomMargin: menuButton.width
        anchors.leftMargin: menuButton.width / 2
        color: menuArea.containsMouse ? Theme.accentColor : "white"
        radius: 8

        Behavior on color { ColorAnimation { duration: 150 } }

        Text {
            anchors.centerIn: parent
            text: "☰"
            color: Theme.textColor
            font.pixelSize: 28
            font.bold: true
        }

        MouseArea {
            id: menuArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: menuDrawer.open()
        }
    }

    // ─── FOOTER STATUS BAR ──────────────────────────────────
    Rectangle {
        id: footer
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: root.height * .03
        color: Theme.bgColor

        Components.StatusBar {
            width: footer.width
            height: footer.height
            anchors.centerIn: footer
        }
    }
}

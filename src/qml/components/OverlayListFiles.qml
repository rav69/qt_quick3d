// ============================================================
// src/qml/components/FileListOverlay.qml
// ============================================================

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ThemeModule 1.0

Rectangle {
    id: root
    anchors.fill: parent
    color: "#50000000"
    visible: false
    z: 20

    property int typeDialogWindow: 0
    property int regimSaveFile: 1
    property var dialogConfig: ({
        0: {
            title: "ЗАГРУЗИТЬ ИСХОДНЫЕ ДАННЫЕ",
            button: "ЗАГРУЗИТЬ",
            confirmText: "Вы действительно хотите\n"+" загрузить файл:\n"
        },
        1: {
            title: "СОХРАНИТЬ ИСХОДНЫЕ ДАННЫЕ",
            button: "СОХРАНИТЬ",
            confirmText: "Файл уже существует.\n"+" Перезаписать файл:\n"
        },
        2: {
            title: "УДАЛИТЬ ИСХОДНЫЕ ДАННЫЕ",
            button: "УДАЛИТЬ",
            confirmText: "Вы действительно хотите\n"+" удалить файл:\n"
        }
    })
    property string selectedPath: ""   // хранит путь выделенного файла
    property string dialogState: "closed" // "select" | "confirm" | "closed"

    property var allFilePaths: []

    signal loadFile(string filePath)
    signal saveFile(string filePath)
    signal deleteFile(string filePath)
    signal closed()

    // ─── Сортировка: папки перед файлами, по алфавиту ───────
    function sortChildren(node) {
        if (node.children) {
            node.children.sort(function(a, b) {
                if (a.isFile !== b.isFile) {
                    return a.isFile ? 1 : -1
                }
                return a.name.localeCompare(b.name)
            })
            for (var k = 0; k < node.children.length; k++) {
                sortChildren(node.children[k])
            }
        }
    }
    // ─── Построение дерева из плоского списка путей ──────────
    function buildTreeFromPaths(paths) {
        var rootNode = { name: "", isFile: false, children: [], depth: 0, fullPath: "" }

        for (var i = 0; i < paths.length; i++) {
            var parts = paths[i].split('/')
            var current = rootNode
            var currentPath = ""
            for (var j = 0; j < parts.length; j++) {
                var part = parts[j]
                if (part === "") continue
                currentPath += (currentPath ? "/" : "") + part
                var isFile = (j === parts.length - 1)
                var child = current.children.find(function(c) { return c.name === part })
                if (!child) {
                    child = {
                        name: part,
                        isFile: isFile,
                        children: [],
                        fullPath: currentPath,
                        depth: j
                    }
                    current.children.push(child)
                }
                current = child
            }
        }
        sortChildren(rootNode)
        return rootNode.children
    }

    function updateFileList(files) {
        allFilePaths = files
        var tree = buildTreeFromPaths(files)
        fileListView.model = tree
    }

    function fileExist(filePath) {
        return allFilePaths.indexOf(filePath) !== -1
    }

    function workToFile(filePath) {
        switch(root.typeDialogWindow) {
        case 0:
        case 2:
            root.dialogState = "confirm"
            break
        case 1:
            console.log(pathNameText.text + fileNameInput.text)
            if (fileExist(pathNameText.text + fileNameInput.text)) {
                root.dialogState = "confirm"
            }
            else {
                root.saveFile(pathNameText.text + fileNameInput.text)
                root.dialogState = "closed"
                root.visible = false
            }
            break
        default:
            break
        }
    }

    onVisibleChanged: {
//        console.log("dialogFiles.width=", dialogFiles.width)
//        console.log("dialogFiles.height=", dialogFiles.height)
        if (visible) {
            dialogState = "select"
        } else {
            dialogState = "closed"
            selectedPath = ""
            fileNameInput.text = selectedPath
        }
    }

    // ─── БЛОКИРОВКА СОБЫТИЙ НА ФОНЕ ──────────────────────────
    MouseArea {
        anchors.fill: parent
        onClicked: {}
        onPressed: {}
    }

    // ─── КАРТОЧКА СПИСКА ──────────────────────────────────────
    Rectangle {
        id: dialogFiles
        width: parent.width * .6
        height: parent.height * 0.85
        anchors.centerIn: parent
        color: Theme.bgColor
        border.color: Theme.accentDim
        border.width: width * .004
        radius: width * .015
        visible: root.dialogState === "select"

        // Используем ColumnLayout для гибкого распределения высоты
        ColumnLayout {
            id: colLay
            anchors.fill: parent
            anchors.margins: dialogFiles.width * .0347
            spacing: dialogFiles.width * .0174

            Text {
                text: root.dialogConfig[root.typeDialogWindow].title
                color: Theme.textHighlight
                font {
                    family: Theme.fontFamily
                    pixelSize: dialogFiles.width * .0347
                    bold: true
                    letterSpacing: font.pixelSize * 0.1//2
//                    letterSpacing: dialogFiles.width * 0.002
                }
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
            }

            Rectangle {
                width: parent.width
                color: Theme.accentDim
                opacity: 0.7
                Layout.fillWidth: true
                Layout.preferredHeight: colLay.height * .005
            }

            Rectangle {
                id: pathName
                Layout.fillWidth: true
                Layout.preferredHeight: colLay.height * 0.1
                color: Theme.bgColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: dialogFiles.width * .0087//5
                    spacing: dialogFiles.width * .0174//10

                    Label {
                        text: "Путь:"
                        color: Theme.textColor
                        font.pixelSize: dialogFiles.width * .0243//14
                    }

                    TextField {
                        id: pathNameText
                        text: root.selectedPath ?
                                  root.selectedPath.substring(
                                      0,
                                      root.selectedPath.lastIndexOf('/') + 1
                                      ) :
                                  ""
                        Layout.fillWidth: true
                        color: Theme.textColor
                        font.pixelSize: dialogFiles.width * .0243//14
                        readOnly: true
                        background: Rectangle {
                            color: Theme.accentDim
                        }
                    }
                }
            }

            Rectangle {
                id: search
                visible: false
                Layout.fillWidth: true
                Layout.preferredHeight: colLay.height * 0.1
                color: Theme.bgColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: dialogFiles.width * .0087//5
                    spacing: dialogFiles.width * .0174//10

                    TextField {
                        id: searchText
                        Layout.fillWidth: true
                        placeholderText: "Поиск"
                        color: Theme.textColor
                        font.pixelSize: dialogFiles.width * .0243//14
                        background: Rectangle {
                            color: Theme.accentDim
                        }
                    }
                }
            }

            Rectangle {
                visible: false
                width: parent.width
                color: Theme.accentDim
                opacity: 0.7
                Layout.fillWidth: true
                Layout.preferredHeight: colLay.height * .005
            }

            ScrollView {
                id: fileScrollView
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: dialogFiles.width * .0868//50
                clip: true

                ScrollBar.vertical.policy: ScrollBar.AsNeeded
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff

                ListView {
                    id: fileListView
                    anchors.fill: parent
                    clip: true
                    model: []

                    delegate: DirectoryItem {
                        width: fileListView.width
                        node: modelData
                        selectedPath: root.selectedPath
                        rowHeight: dialogFiles.width * .0434
                        fontSize: dialogFiles.width * .0243
                        onItemClicked: {
                            root.selectedPath = filePath
                            fileNameInput.text = root.selectedPath.split('/').pop()
                        }
                        onItemDoubleClicked: workToFile(filePath)
                    }
                }
            }

            Rectangle {
                visible: root.typeDialogWindow === root.regimSaveFile
                Layout.fillWidth: true
                Layout.preferredHeight: colLay.height * 0.1
                color: Theme.bgColor

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: dialogFiles.width * .0087//5
                    spacing: dialogFiles.width * .0174//10

                    Label {
                        text: "Введите имя файла"
                        color: Theme.textColor
                        font.pixelSize: dialogFiles.width * .0243//14
                    }

                    TextField {
                        id: fileNameInput
                        Layout.fillWidth: true
                        placeholderText: "имя файла"
                        color: Theme.textColor
                        font.pixelSize: dialogFiles.width * .0243//14
                        background: Rectangle {
                            color: Theme.accentDim
                        }
                    }
                }
            }

            Row {
                id: row
                Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                Layout.preferredHeight: colLay.height * .1
                spacing: colLay.width * .2

                TacticalButton {
                    buttonText: root.dialogConfig[root.typeDialogWindow].button
                    indicatorVisible: false
                    width: colLay.width * .3
                    height: row.height
                    buttonFontSize: dialogFiles.width * .0208
                    enabled: root.typeDialogWindow === root.regimSaveFile ?
                                 fileNameInput.text !== "" :
                                 selectedPath !== ""
                    onClicked: {
                        console.log("type:", root.typeDialogWindow)
                        if (root.typeDialogWindow === root.regimSaveFile)
                            workToFile(root.selectedPath)
                        else
                            if (root.selectedPath)
                                workToFile(root.selectedPath)
                    }
                }
                TacticalButton {
                    buttonText: "ЗАКРЫТЬ"
                    indicatorVisible: false
                    width: colLay.width * .3
                    height: row.height
                    buttonFontSize: dialogFiles.width * .0208
                    onClicked: {
                        root.visible = false
                    }
                }
            }
        }
    }

    Rectangle {
        id: attentionOverlay

        anchors.fill: parent
        color: "transparent"
        Rectangle {
            id: attentionDF
            width: parent.width * 0.4
            height: parent.height * 0.4
            anchors.centerIn: parent
            color: Theme.bgColor
            border.color: Theme.accentDim
            border.width: width * .005
            radius: width * .02
            visible: root.dialogState === "confirm"

            MouseArea {
                anchors.fill: root
                onClicked: {}
                onPressed: {}
            }

            ColumnLayout {
                id: colLayOverlay
                anchors.fill: parent
                anchors.margins: dialogFiles.width * .0347//20
                spacing: dialogFiles.width * .0174//10

                Text {
                    text: "ВНИМАНИЕ!!!\n\n" +
                          root.dialogConfig[root.typeDialogWindow].confirmText + '"' +
                          (root.typeDialogWindow === root.regimSaveFile ?
                          fileNameInput.text + '"':
                          root.selectedPath.split('/').pop() + '"')


                    color: Theme.textHighlight
                    font {
                        family: Theme.fontFamily
                        pixelSize: dialogFiles.width * .0347
                        bold: true
                        letterSpacing: font.pixelSize * 0.1//2
    //                    letterSpacing: dialogFiles.width * 0.002

                    }
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                    Layout.preferredHeight: implicitHeight
                }

                Row {
                    id: rowOverlay
                    Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
                    Layout.preferredHeight: colLayOverlay.height * .25
                    spacing: colLayOverlay.width * .2

                    TacticalButton {
                        buttonText: "ДА"
                        indicatorVisible: false
                        width: colLayOverlay.width * .3
                        height: rowOverlay.height
                        buttonFontSize: dialogFiles.width * .0208
                        onClicked: {
                            switch (root.typeDialogWindow) {
                            case 0:
                                root.loadFile(root.selectedPath)
                                break
                            case 1:
                                root.saveFile(root.selectedPath)
                                break
                            case 2:
                                root.deleteFile(root.selectedPath)
                                break
                            }
                            root.dialogState = "closed"
                            root.visible = false
                        }
                    }
                    TacticalButton {
                        buttonText: "НЕТ"
                        indicatorVisible: false
                        width: colLayOverlay.width * .3
                        height: rowOverlay.height
                        buttonFontSize: dialogFiles.width * .0208
                        onClicked: {
                            root.dialogState = "select"
                        }
                    }
                }
            }
        }
    }
}

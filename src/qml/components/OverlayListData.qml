// ============================================================
// src/qml/components/OverlayListData.qml
// ============================================================

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ThemeModule 1.0

Rectangle {
    id: root
    anchors.fill: parent
    color: "#80000000"
    visible: false
    z: 30

    // ─── СВОЙСТВА ──────────────────────────────────────────────
    property string titleText: "Empty"
    property var listModel: ["Empty"]
    property int initialIndex: 0

    // ─── СИГНАЛЫ ──────────────────────────────────────────────
    signal selected(string text)
    signal closed()

    // ─── БЛОКИРОВКА КЛИКОВ ──────────────────────────────────
    MouseArea {
        anchors.fill: parent
        onClicked: {}
        onPressed: {}
    }

    // ─── КАРТОЧКА ВЫБОРА ──────────────────────────────────────
    Rectangle {
        id: overlay
        width: parent.width * .3
        height: width * 1.2
        anchors.centerIn: parent
        color: Theme.bgColor
        border.color: Theme.accentDim
        border.width: width * .0069
        radius: width * .0278

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: overlay.width * .0694
            spacing: overlay.width * .0417

            Text {
                text: root.titleText
                color: Theme.textHighlight
                font {
                    family: Theme.fontFamily
                    pixelSize: overlay.width * .0625
                    bold: true
                    letterSpacing: overlay.width * .0069
                }
                Layout.fillWidth: true
                Layout.preferredHeight: implicitHeight
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: overlay.width * .0035
                color: Theme.accentDim
                opacity: .7
            }

            ListView {
                id: listView
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: root.listModel
                clip: true
                highlight: Rectangle {
                    color: Theme.accentColor
                    opacity: .5
                    radius: overlay.width * .0139
                }
                highlightFollowsCurrentItem: true
                currentIndex: root.initialIndex

                delegate: Item {
                    width: listView.width
                    height: overlay.width * .1389

                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: Theme.textColor
                        font {
                            family: Theme.fontFamily
                            pixelSize: overlay.width * .0486
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            listView.currentIndex = index
                        }
                        onDoubleClicked: {
                            var selectedText = modelData
                            root.selected(selectedText)
                            root.visible = false
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: overlay.width * .1389
                spacing: overlay.width * .0694

                TacticalButton {
                    buttonText: "ВВОД"
                    Layout.fillWidth: true
                    buttonFontSize: overlay.width * .0486
                    indicatorVisible: false
                    onClicked: {
                        var selectedText = listView.model[listView.currentIndex]
                        root.selected(selectedText)
                        root.visible = false
                    }
                }
                TacticalButton {
                    buttonText: "ЗАКРЫТЬ"
                    Layout.fillWidth: true
                    buttonFontSize: overlay.width * .0486
                    indicatorVisible: false
                    onClicked: {
                        root.visible = false
                        root.closed()
                    }
                }
            }
        }
    }

    onVisibleChanged: {
        if (visible) {
            listView.currentIndex = root.initialIndex
        }
    }
}

// ============================================================
// src/qml/components/WorkModeSwitch.qml
// ============================================================
import QtQuick 2.15
import ThemeModule 1.0

Item {
    id: control

    property string label: ""
    property bool checked: false

    // Высота ряда (под стиль пунктов меню = 50).
    height: 50

    signal toggled(bool checked)

    // ─── Надпись (к левому краю) ─────────────────────────
    Text {
        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.verticalCenter: parent.verticalCenter
        text: control.label
        color: Theme.textColor
        font {
            family: Theme.fontFamily
            pixelSize: 14
            bold: true
        }
    }

    // ─── Переключатель (к правому краю) ──────────────────
    Rectangle {
        id: track
        width: 46
        height: 24
        radius: 2
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: parent.verticalCenter

        color: control.checked ? Qt.darker(Theme.accentColor, 1.2) : "transparent"
        border.width: Theme.buttonBorderWidth
        border.color: control.checked ? Theme.accentColor : Theme.accentDim
        Behavior on color { ColorAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }

        // «Ручка»
        Rectangle {
            id: knob
            width: 16
            height: 16
            radius: 2
            anchors.verticalCenter: parent.verticalCenter
            x: control.checked ? track.width - width - 4 : 4

            color: control.checked ? Theme.textHighlight : Theme.accentDim
            Behavior on x { NumberAnimation { duration: 150; easing.type: Easing.InOutQuad } }
            Behavior on color { ColorAnimation { duration: 150 } }
        }
    }

    // ─── Индикатор состояния ВКЛ/ВЫКЛ ────────────────────
    Text {
        anchors.right: track.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        text: control.checked ? "Тренаж" : "Боевой"
        color: Theme.accentColor
//        color: control.checked ? Theme.accentColor : Theme.accentDim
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
            control.checked = !control.checked
            control.toggled(control.checked)
        }
    }
}

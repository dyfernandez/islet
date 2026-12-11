// SPDX-License-Identifier: GPL-3.0-or-later
//
// A linha de timers do Início: os atalhos (5, 10, 25 min e "+ outro"), o campo para digitar a
// duração e, com um timer rodando, o tempo, pausar e cancelar. Só desenha; a contagem é do
// Countdown (src/features/countdown.h), que chega como contexto.
import QtQuick

Item {
    id: view

    property bool shown: false
    property bool customOpen: false          // o campo de "+ outro" está aberto (quem usa guarda isso)
    signal timerChosen(int seconds)
    signal customRequested()
    signal customClosed()
    signal customStarted()

    function focusCustom() { customField.forceActiveFocus() }

    height: 32
    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    // Sem timer: 5, 10, 25 e "+ outro".
    Row {
        visible: !countdown.active && !view.customOpen
        spacing: 8
        anchors.verticalCenter: parent.verticalCenter
        Repeater {
            model: [{t: "5 min", s: 300}, {t: "10 min", s: 600}, {t: "25 min", s: 1500}]
            Rectangle {
                required property var modelData
                width: chipText.implicitWidth + 28
                height: 32
                radius: 16
                color: chipArea.pressed ? Theme.trackColor : chipArea.containsMouse ? Theme.surfaceInner2 : Theme.surfaceInner
                Text { id: chipText; anchors.centerIn: parent; text: modelData.t; color: Theme.text; font.pixelSize: Theme.fontSecondary; font.weight: Font.Medium }
                MouseArea { id: chipArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: view.timerChosen(modelData.s) }
            }
        }
        Rectangle {
            width: otherText.implicitWidth + 28
            height: 32
            radius: 16
            color: otherArea.pressed ? Theme.trackColor : otherArea.containsMouse ? Theme.surfaceInner2 : Theme.surfaceInner
            Text { id: otherText; anchors.centerIn: parent; text: "+ outro"; color: Theme.textSecondaryNew; font.pixelSize: Theme.fontSecondary; font.weight: Font.Medium }
            MouseArea {
                id: otherArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: view.customRequested()
            }
        }
    }

    // "+ outro": digita a duração (7, 7m, 90s, 1h30, 25:00).
    Rectangle {
        visible: view.customOpen && !countdown.active
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 32
        radius: 16
        color: Theme.fill
        border.width: 1
        border.color: customField.activeFocus ? Theme.blue : Theme.hairline
        TextInput {
            id: customField
            anchors.left: parent.left
            anchors.right: startHint.left
            anchors.leftMargin: 14
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.text
            font.pixelSize: 14
            clip: true
            onVisibleChanged: if (visible) { text = ""; forceActiveFocus() }
            onAccepted: { if (countdown.start(text, "")) view.customStarted() }
            Keys.onEscapePressed: view.customClosed()
            Text {
                visible: customField.text === ""
                text: "Ex.: 7, 90s, 1h30, 25:00"
                color: Theme.textSecondary
                font.pixelSize: 14
            }
        }
        Text {
            id: startHint
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            text: "Enter"
            color: Theme.textSecondary
            font.pixelSize: 12
        }
    }

    // Timer em andamento: tempo, pausar e cancelar.
    Item {
        visible: countdown.active
        anchors.fill: parent
        Icon {
            id: runIcon
            name: "timer"
            size: 18
            color: countdown.paused ? Theme.textSecondary : Theme.orange
            anchors.verticalCenter: parent.verticalCenter
            x: 4
        }
        Text {
            anchors.left: runIcon.right
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: TimeFormat.remaining(countdown.remainingMs)
            color: countdown.paused ? Theme.textSecondary : Theme.orange
            font.pixelSize: 20
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
        Text {
            anchors.right: runButtons.left
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "toca às " + countdown.endsAtText
            color: Theme.textSecondary
            font.pixelSize: 12
            visible: !countdown.paused
        }
        Row {
            id: runButtons
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            Rectangle {
                width: 32; height: 32; radius: 16
                color: pauseArea.pressed ? "#40EBEBF5" : Theme.fill
                Icon { anchors.centerIn: parent; name: countdown.paused ? "play" : "pause"; filled: true; size: 16 }
                MouseArea { id: pauseArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.paused ? countdown.resume() : countdown.pause() }
            }
            Rectangle {
                width: 32; height: 32; radius: 16
                color: cancelArea.pressed ? "#40EBEBF5" : Theme.fill
                Icon { anchors.centerIn: parent; name: "close"; size: 14 }
                MouseArea { id: cancelArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.cancel() }
            }
        }
    }
}

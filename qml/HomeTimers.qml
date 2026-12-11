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
    function startCustom() { if (countdown.start(customField.text, "")) view.customStarted() }

    height: countdown.active ? 60 : view.customOpen ? 62 : 32
    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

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
            Text { id: otherText; anchors.centerIn: parent; text: "+ outro"; color: Theme.textSecondary; font.pixelSize: Theme.fontSecondary; font.weight: Font.Medium }
            MouseArea {
                id: otherArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: view.customRequested()
            }
        }
    }

    // "+ outro": digita a duração (7, 7m, 90s, 1h30, 25:00). Campo de 40 com anel de foco
    // laranja, botão "Iniciar" e a dica embaixo.
    Item {
        visible: view.customOpen && !countdown.active
        anchors.fill: parent
        Rectangle {
            id: customBox
            anchors.left: parent.left
            anchors.right: startButton.left
            anchors.rightMargin: Theme.space2
            height: 40
            radius: 20
            color: Theme.surfaceInner
            border.width: customField.activeFocus ? 2 : 0
            border.color: Theme.orange
            TextInput {
                id: customField
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                font.pixelSize: Theme.fontBody
                clip: true
                onVisibleChanged: if (visible) { text = ""; forceActiveFocus() }
                onAccepted: view.startCustom()
                Keys.onEscapePressed: view.customClosed()
                Text {
                    visible: customField.text === ""
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Ex.: 7, 90s, 1h30, 25:00"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontBody
                }
            }
        }
        Rectangle {
            id: startButton
            anchors.right: parent.right
            width: startLabel.implicitWidth + 36
            height: 40
            radius: 20
            color: startArea.pressed ? "#CCFF9F0A" : Theme.orange
            Text { id: startLabel; anchors.centerIn: parent; text: "Iniciar"; color: "black"; font.pixelSize: Theme.fontSecondary; font.weight: Font.DemiBold }
            MouseArea { id: startArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.startCustom() }
        }
        Text {
            anchors.top: customBox.bottom
            anchors.topMargin: Theme.space1 + 2
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Enter inicia · Esc cancela"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
        }
    }

    // Timer em andamento: cartão com o anel, o tempo, quando toca e os botões.
    Rectangle {
        visible: countdown.active
        anchors.fill: parent
        radius: Theme.radiusInner
        color: Theme.surfaceInner

        Item {
            id: runRing
            x: 10
            width: 40
            height: 40
            anchors.verticalCenter: parent.verticalCenter
            Rectangle {   // trilho
                anchors.fill: parent
                radius: 20
                color: "transparent"
                border.width: 3
                border.color: Theme.trackColor
            }
            Ring {
                anchors.fill: parent
                progress: countdown.durationMs > 0 ? countdown.remainingMs / countdown.durationMs : 0
                color: countdown.paused ? Theme.textSecondary : Theme.orange
                cornerRadius: 20
                lineWidth: 3
            }
            Icon {
                anchors.centerIn: parent
                name: "timer"
                size: 16
                color: countdown.paused ? Theme.textSecondary : Theme.orange
            }
        }
        Column {
            anchors.left: runRing.right
            anchors.leftMargin: Theme.space3
            anchors.right: runButtons.left
            anchors.rightMargin: Theme.space2
            anchors.verticalCenter: parent.verticalCenter
            Text {
                text: TimeFormat.remaining(countdown.remainingMs)
                color: countdown.paused ? Theme.textSecondary : Theme.orange
                font.pixelSize: 20
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
            }
            Text {
                width: parent.width
                text: countdown.paused ? "pausado"
                      : (countdown.label !== "" ? countdown.label + " · " : "") + "toca às " + countdown.endsAtText
                color: Theme.textSecondary
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        Row {
            id: runButtons
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.space2
            Rectangle {
                width: 36; height: 36; radius: 18
                color: pauseArea.pressed ? Theme.trackColor : Theme.surfaceInner2
                Icon { anchors.centerIn: parent; name: countdown.paused ? "play" : "pause"; filled: true; size: 16 }
                MouseArea { id: pauseArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.paused ? countdown.resume() : countdown.pause() }
            }
            Rectangle {
                width: 36; height: 36; radius: 18
                color: cancelArea.pressed ? Theme.trackColor : Theme.surfaceInner2
                Icon { anchors.centerIn: parent; name: "close"; size: 16 }
                MouseArea { id: cancelArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.cancel() }
            }
        }
    }
}

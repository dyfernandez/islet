// SPDX-License-Identifier: GPL-3.0-or-later
//
// O Início (408 de largura, raio 32, padding 16): o relógio como protagonista, a data, a
// bateria do celular, a engrenagem das configurações e o cartão "Tocando agora". Só desenha;
// o que abre e fecha o Início fica com quem usa. A linha de timers vem logo abaixo (HomeTimers).
import QtQuick

Item {
    id: view

    property bool shown: false
    property string clock: ""
    property string date: ""
    property bool showsNow: false            // mostra "Tocando agora"
    required property var player             // o Mpris
    required property var battery            // a PhoneBattery
    property real discAngle: 0
    signal nowPlayingClicked()

    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    // Linha de cima: relógio 32/600 e data à esquerda; bateria do celular e engrenagem à direita.
    Item {
        x: Theme.space4
        y: Theme.space4
        width: parent.width - 2 * Theme.space4
        height: 32

        Text {
            id: homeClock
            anchors.verticalCenter: parent.verticalCenter
            text: config.homeClock ? view.clock : "Islet"
            color: Theme.text
            font.pixelSize: Theme.fontClock
            font.weight: Font.DemiBold
            font.letterSpacing: -0.5
            font.features: { "tnum": 1 }
        }
        Text {
            visible: config.homeClock
            anchors.left: homeClock.right
            anchors.leftMargin: 10
            anchors.baseline: homeClock.baseline
            text: view.date
            color: Theme.textSecondaryNew
            font.pixelSize: Theme.fontSecondary
        }

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.space2

            Row {
                visible: config.homeBattery && view.battery.charge >= 0
                spacing: Theme.space1
                anchors.verticalCenter: parent.verticalCenter
                readonly property bool low: view.battery.charge <= 15 && !view.battery.charging
                readonly property color tone: low ? Theme.red : Theme.textSecondaryNew
                Icon {
                    name: view.battery.charging ? "battery-charging" : parent.low ? "battery-low" : "smartphone"
                    animation: view.battery.charging ? "fillup" : parent.low ? "pulse" : "none"
                    color: parent.tone
                    size: 16
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: view.battery.charge + "%"
                    color: parent.tone
                    font.pixelSize: Theme.fontSecondary
                    font.features: { "tnum": 1 }
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            // Engrenagem: círculo de 32 com o ícone de 16.
            Rectangle {
                width: 32
                height: 32
                radius: 16
                color: homeGearArea.pressed ? Theme.surfaceInner2 : homeGearArea.containsMouse ? Theme.surfaceInner2 : Theme.surfaceInner
                anchors.verticalCenter: parent.verticalCenter
                Icon {
                    anchors.centerIn: parent
                    name: "settings"
                    size: 16
                    color: homeGearArea.containsMouse ? Theme.text : Theme.textSecondaryNew
                }
                MouseArea {
                    id: homeGearArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.open()
                }
            }
        }
    }

    // "Tocando agora": clicar abre o player completo. Padding 10, raio 16 (32 - 16).
    Rectangle {
        visible: view.showsNow
        x: Theme.space4
        y: Theme.space4 + 32 + Theme.space3
        width: parent.width - 2 * Theme.space4
        height: 60
        radius: Theme.radiusInner
        color: Theme.surfaceInner

        MouseArea {
            anchors.fill: parent
            onClicked: view.nowPlayingClicked()
        }
        ArtImage {
            id: homeArt
            width: 40
            height: 40
            radius: 20
            disc: true
            rotation: view.discAngle
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            source: view.player.artUrl
        }
        Column {
            anchors.left: homeArt.right
            anchors.leftMargin: 10
            anchors.right: homePlay.left
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            Text {
                width: parent.width
                text: view.player.title
                color: Theme.text
                font.pixelSize: Theme.fontBody
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: view.player.artist
                color: Theme.textSecondaryNew
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        // Botão de tocar/pausar: círculo de 36.
        Rectangle {
            id: homePlay
            width: 36
            height: 36
            radius: 18
            color: Theme.surfaceInner2
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            Icon {
                anchors.centerIn: parent
                name: view.player.playing ? "pause" : "play"
                filled: true
                size: 16
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: view.player.playPause()
            }
        }
    }
}

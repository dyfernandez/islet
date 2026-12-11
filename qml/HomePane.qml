// SPDX-License-Identifier: GPL-3.0-or-later
//
// O Início: hora e data, bateria do celular, engrenagem das configurações e o "Tocando agora".
// Só desenha; o que abre e fecha o Início fica com quem usa.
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

    // Linha de cima: hora e data à esquerda; bateria do celular e engrenagem à direita.
    Item {
        x: 22
        y: 16
        width: parent.width - 44
        height: 24

        Text {
            id: homeClock
            anchors.verticalCenter: parent.verticalCenter
            text: config.homeClock ? view.clock : "Islet"
            color: Theme.text
            font.pixelSize: 22
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
        Text {
            visible: config.homeClock
            anchors.left: homeClock.right
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: view.date
            color: Theme.textSecondary
            font.pixelSize: 13
        }

        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            Row {
                visible: config.homeBattery && view.battery.charge >= 0
                spacing: 4
                anchors.verticalCenter: parent.verticalCenter
                readonly property bool low: view.battery.charge <= 15 && !view.battery.charging
                readonly property color tone: low ? Theme.red : Theme.textSecondary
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
                    font.pixelSize: 13
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
            Icon {
                name: "settings"
                size: 18
                color: homeGearArea.containsMouse ? Theme.text : Theme.textSecondary
                anchors.verticalCenter: parent.verticalCenter
                MouseArea {
                    id: homeGearArea
                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.open()
                }
            }
        }
    }

    // "Tocando agora": clicar abre o player completo.
    Rectangle {
        visible: view.showsNow
        x: 16
        y: 52
        width: parent.width - 32
        height: 48
        radius: 16   // 30 (pílula) menos a margem de 14: concêntrico
        color: Theme.fill

        MouseArea {
            anchors.fill: parent
            onClicked: view.nowPlayingClicked()
        }
        ArtImage {
            id: homeArt
            width: 34
            height: 34
            radius: 17
            disc: true
            rotation: view.discAngle
            anchors.left: parent.left
            anchors.leftMargin: 8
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
                font.pixelSize: 14
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: view.player.artist
                color: Theme.textSecondary
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
        Icon {
            id: homePlay
            name: view.player.playing ? "pause" : "play"
            filled: true
            size: 20
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            MouseArea {
                anchors.fill: parent
                anchors.margins: -8
                onClicked: view.player.playPause()
            }
        }
    }
}

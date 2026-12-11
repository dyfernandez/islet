// SPDX-License-Identifier: GPL-3.0-or-later
//
// O player compacto: capa girando, título, sino com a quantidade de avisos e as barrinhas (ou o
// tempo do timer). Só desenha; o que toca vem do Mpris (src/sources/mpris.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var player             // o Mpris
    required property var timer              // o Countdown
    property int notifCount: 0               // avisos recentes (o sino vermelho)
    property real discAngle: 0
    property real phase: 0                   // relógio das barrinhas, em segundos
    property bool marqueeActive: true

    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    ArtImage {
        id: smallArt
        width: 24
        height: 24
        radius: 12
        disc: true
        rotation: view.discAngle
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        source: view.player.artUrl
    }

    // Sino vermelho com a quantidade de notificações recentes (some quando não há).
    Rectangle {
        id: bellBadge
        visible: view.notifCount > 0 && !view.timer.active
        anchors.right: bars.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        height: 18
        width: bellRow.implicitWidth + 12
        radius: 9
        color: Theme.red

        Row {
            id: bellRow
            anchors.centerIn: parent
            spacing: 2
            Icon {
                name: "bell"
                filled: true
                size: 11
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: view.notifCount
                color: "white"
                font.pixelSize: 12
                font.bold: true
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    MarqueeText {
        anchors.left: smallArt.right
        anchors.leftMargin: 10
        anchors.right: bellBadge.visible ? bellBadge.left : view.timer.active ? compactTime.left : bars.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        text: view.player.title
        color: "white"
        pixelSize: 13
        active: view.marqueeActive
    }

    // Com timer rodando, o tempo (laranja) ocupa o lugar das barrinhas.
    Text {
        id: compactTime
        visible: view.timer.active
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        text: TimeFormat.remaining(view.timer.remainingMs)
        color: view.timer.paused ? Theme.textSecondary : Theme.orange
        font.pixelSize: 14
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 }
    }

    // Barrinhas que dançam enquanto toca.
    Row {
        id: bars
        visible: !view.timer.active
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        height: 14

        Repeater {
            model: 4
            Rectangle {
                id: bar
                required property int index
                width: 3
                radius: 1.5
                color: Theme.green
                anchors.verticalCenter: parent.verticalCenter

                // Cada barra tem um ritmo um pouco diferente (ciclo de 0,56 s + 0,14 s por barra).
                // Pausado, volta ao repouso suavemente.
                height: view.player.playing
                        ? 4 + 10 * (0.5 + 0.5 * Math.sin(view.phase * 2 * Math.PI / (0.56 + 0.14 * index)))
                        : 4
                Behavior on height {
                    enabled: !view.player.playing
                    NumberAnimation { duration: motion.duration(200); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut }
                }
            }
        }
    }
}

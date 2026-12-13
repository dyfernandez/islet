// SPDX-License-Identifier: GPL-3.0-or-later
//
// O player compacto: capa girando, título, sino com a quantidade de avisos e as barrinhas (ou o
// tempo do timer). Só desenha; o que toca vem do Mpris (src/sources/mpris.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var player             // o Mpris
    required property var timer              // o Countdown ou o FocusSession
    property color tone: Theme.orange
    property bool focusing: false
    property string volumeText: ""           // "55%" logo depois de rolar (no lugar das barrinhas)
    property int notifCount: 0               // avisos recentes (o sino vermelho)
    property real discAngle: 0
    property real phase: 0                   // relógio das barrinhas, em segundos
    property bool marqueeActive: true

    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

    ArtImage {
        id: smallArt
        width: 24
        height: 24
        radius: 12
        disc: true
        rotation: view.discAngle
        anchors.left: parent.left
        anchors.leftMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        source: view.player.artUrl
    }

    // Sino vermelho com a quantidade de avisos guardados (some quando não há).
    Row {
        id: bellBadge
        visible: view.notifCount > 0 && !view.timer.active
        anchors.right: bars.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4
        Icon { name: "bell"; filled: true; size: 14; color: Theme.red; anchors.verticalCenter: parent.verticalCenter }
        Text {
            text: view.notifCount
            color: Theme.red
            font.pixelSize: 12
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    MarqueeText {
        anchors.left: smallArt.right
        anchors.leftMargin: 10
        anchors.right: bellBadge.visible ? bellBadge.left : view.timer.active ? (view.focusing ? focusIcon.left : compactTime.left) : bars.left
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
        visible: view.timer.active && view.volumeText === ""
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        text: TimeFormat.remaining(view.timer.remainingMs)
        color: view.timer.paused ? Theme.textSecondary : view.tone
        font.pixelSize: Theme.fontSecondary
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 }
    }

    Icon {
        id: focusIcon
        visible: compactTime.visible && view.focusing
        anchors.right: compactTime.left
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        name: "target"
        size: 14
        color: compactTime.color
    }

    Text {
        visible: view.volumeText !== ""
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        text: view.volumeText
        color: Theme.text
        font.pixelSize: Theme.fontSecondary
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 }
    }

    // Barrinhas que dançam enquanto toca.
    Row {
        id: bars
        visible: !view.timer.active && view.volumeText === ""
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 3.5
        height: 14

        Repeater {
            model: 3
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

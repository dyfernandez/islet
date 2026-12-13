// SPDX-License-Identifier: GPL-3.0-or-later
//
// O player expandido (408 de largura, raio 32, padding 16): disco de 96, título, artista, os
// botões agrupados, progresso e, embaixo, a lista de avisos recentes. A bateria do celular e a
// engrenagem ficam no Início. Só desenha; o que toca vem do Mpris (src/sources/mpris.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    property bool expanded: false
    required property var player             // o Mpris
    property real discAngle: 0
    signal coverSampled(var image)            // a capa como está na tela, para tirar a cor
    signal coverGone()                        // a faixa não tem capa (ainda)

    // Só dá para fotografar o que está visível: espera o player aparecer e a capa carregar.
    Timer {
        interval: 400
        running: view.shown && bigArt.ready
        onTriggered: bigArt.grabToImage(result => view.coverSampled(result.image))
    }
    Connections {
        target: view.player
        function onChanged() {
            if (!bigArt.ready)
                view.coverGone()
            else if (view.shown)
                bigArt.grabToImage(result => view.coverSampled(result.image))
        }
    }

    property bool volumeMode: false          // a barra de volume ocupa o lugar dos botões
    required property var recent             // o History (avisos recentes)
    property bool historyOpen: false
    property bool replyActive: false
    signal volumeModeToggled()
    signal historyOpenRequested()
    signal replyRequested(var notification)

    // Altura do bloco do player (sem a lista de recentes): 16 + 96 + 14 + 4 + 6 + 13 + 16.
    readonly property int contentHeight: 165

    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

    Item {
        id: mediaPane
        anchors.fill: parent
        visible: view.player.hasPlayer

        ArtImage {
            id: bigArt
            width: 96
            height: 96
            radius: 48
            disc: true
            rotation: view.discAngle
            anchors.left: parent.left
            anchors.leftMargin: Theme.space4
            anchors.top: parent.top
            anchors.topMargin: Theme.space4
            source: view.player.artUrl
        }

        // Título e artista em cima; os botões embaixo, alinhados à esquerda do texto.
        Column {
            anchors.left: bigArt.right
            anchors.leftMargin: Theme.space4
            anchors.right: parent.right
            anchors.rightMargin: Theme.space4
            anchors.top: bigArt.top
            spacing: 2

            MarqueeText {
                width: parent.width
                text: view.player.title
                color: Theme.text
                pixelSize: Theme.fontTitle
                bold: true
                active: view.expanded
            }
            Text {
                width: parent.width
                text: view.player.artist
                visible: text !== ""   // sem artista, a linha some (o Column fecha o espaço)
                color: Theme.textSecondary
                font.pixelSize: Theme.fontBody
                elide: Text.ElideRight
            }
        }

        // Botões: anterior (36), tocar/pausar (44, círculo branco), próxima (36) e o volume à direita.
        Row {
            id: controls
            anchors.left: bigArt.right
            anchors.leftMargin: Theme.space4
            anchors.right: parent.right
            anchors.rightMargin: Theme.space4
            anchors.bottom: bigArt.bottom
            height: 44
            spacing: 6
            opacity: view.volumeMode ? 0 : 1
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: motion.duration(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            Item {
                width: 36; height: 36
                anchors.verticalCenter: parent.verticalCenter
                Icon { anchors.centerIn: parent; size: 22; name: "previous"; filled: true }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.player.previous() }
            }
            Rectangle {
                width: 44; height: 44; radius: 22
                color: "white"
                anchors.verticalCenter: parent.verticalCenter
                Icon {
                    anchors.centerIn: parent
                    size: 22
                    color: "black"
                    name: view.player.playing ? "pause" : "play"
                    filled: true
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.player.playPause() }
            }
            Item {
                width: 36; height: 36
                anchors.verticalCenter: parent.verticalCenter
                Icon { anchors.centerIn: parent; size: 22; name: "next"; filled: true }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.player.next() }
            }
            Item { width: controls.width - 36 - 44 - 36 - (volumeButton.visible ? 36 + 6 : 0) - 3 * 6; height: 1 }

            // Só aparece se o player deixa controlar o volume.
            Item {
                id: volumeButton
                width: 36; height: 36
                anchors.verticalCenter: parent.verticalCenter
                visible: view.player.volume >= 0
                Icon {
                    anchors.centerIn: parent
                    name: view.player.volume <= 0 ? "volume-mute" : view.player.volume < 0.5 ? "volume-low" : "volume-high"
                    size: 20
                    color: Theme.textSecondary
                }
                MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.volumeModeToggled() }
            }
        }

        // Barra de volume no lugar dos botões: ícone, controle deslizante e a porcentagem.
        Item {
            id: volumeRow
            anchors.left: bigArt.right
            anchors.leftMargin: Theme.space4
            anchors.right: parent.right
            anchors.rightMargin: Theme.space4
            anchors.bottom: bigArt.bottom
            height: 44
            opacity: view.volumeMode ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: motion.duration(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            readonly property real value: Math.max(0, view.player.volume)

            MouseArea {   // o ícone volta aos botões
                id: volumeBack
                width: 28; height: parent.height
                anchors.left: parent.left
                cursorShape: Qt.PointingHandCursor
                onClicked: view.volumeModeToggled()
                Icon {
                    anchors.centerIn: parent
                    name: view.player.volume <= 0 ? "volume-mute" : view.player.volume < 0.5 ? "volume-low" : "volume-high"
                    size: 20
                    color: Theme.green
                }
            }

            Rectangle {
                id: volumeTrack
                anchors.left: volumeBack.right
                anchors.leftMargin: 10
                anchors.right: percent.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                height: 6
                radius: 3
                color: Theme.trackColor

                Rectangle {
                    width: volumeTrack.width * volumeRow.value
                    height: parent.height
                    radius: 3
                    color: "white"
                }
                Rectangle {
                    width: 16
                    height: 16
                    radius: 8
                    color: "white"
                    anchors.verticalCenter: parent.verticalCenter
                    x: volumeTrack.width * volumeRow.value - width / 2
                }
            }

            Text {
                id: percent
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: 36
                horizontalAlignment: Text.AlignRight
                color: Theme.text
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
                text: Math.round(volumeRow.value * 100) + "%"
            }

            // Área de toque mais alta que a barra (6 px é difícil de acertar).
            MouseArea {
                anchors.left: volumeTrack.left
                anchors.right: volumeTrack.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: -8
                anchors.rightMargin: -8
                height: parent.height

                function setFrom(mouseX) {
                    // mouseX é relativo a esta área; a barra começa 8 px depois.
                    view.player.setVolume((mouseX - 8) / volumeTrack.width)
                }
                onPressed: mouse => setFrom(mouse.x)
                onPositionChanged: mouse => { if (pressed) setFrom(mouse.x) }
            }
        }

        // Progresso: faixa de 4 px na largura toda e, embaixo, os tempos.
        Rectangle {
            id: track
            anchors.left: parent.left
            anchors.leftMargin: Theme.space4
            anchors.right: parent.right
            anchors.rightMargin: Theme.space4
            y: Theme.space4 + 96 + 14
            height: 4
            radius: 2
            color: Theme.trackColor

            Rectangle {
                width: track.width * view.player.progress
                height: parent.height
                radius: 2
                color: "white"
                // Só anima com a pílula aberta: uma animação escondida ainda mantém a tela
                // redesenhando e custava ~3 pontos de CPU com a pílula compacta.
                Behavior on width { enabled: view.expanded; NumberAnimation { duration: 900 } }
            }
        }

        // Tempo decorrido (esquerda) e o que falta (direita). Só aparecem quando o player
        // informa; alguns (como páginas web) não informam.
        Text {
            anchors.left: track.left
            anchors.top: track.bottom
            anchors.topMargin: 6
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.features: { "tnum": 1 }   // dígitos de mesma largura: o texto não "dança"
            visible: view.player.positionSeconds > 0 || view.player.lengthSeconds > 0
            text: TimeFormat.clock(view.player.positionSeconds)
        }
        Text {
            anchors.right: track.right
            anchors.top: track.bottom
            anchors.topMargin: 6
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.features: { "tnum": 1 }
            visible: view.player.lengthSeconds > 0
            // Tempo que falta (como no iPhone); se a posição passar do total, mostra zero.
            text: "\u2212" + TimeFormat.clock(Math.max(0, view.player.lengthSeconds - view.player.positionSeconds))
        }
    }

    // Notificações recentes: fechado mostra só a mais nova, com "+N" para as outras; um clique
    // abre a lista (até 5). Clicar numa linha a dispensa.
    readonly property alias historyHeight: historyList.height

    HistoryList {
        id: historyList
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4
        y: view.player.hasPlayer ? view.contentHeight + 4 : 10
        visible: !view.replyActive      // com a resposta aberta a lista sai da frente (ver Pill.qml)
        entries: view.recent
        open: view.historyOpen
        replyActive: view.replyActive
        onOpenRequested: view.historyOpenRequested()
        onReplyRequested: n => view.replyRequested(n)
    }
}

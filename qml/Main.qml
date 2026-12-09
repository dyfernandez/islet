// SPDX-License-Identifier: GPL-3.0-or-later
//
// A janela da ilha. Ela é transparente e fixa; só a "pílula" dentro dela muda
// de tamanho. (Redimensionar a janela a cada quadro seria pesado no Wayland.)

import QtQuick
import QtQuick.Window
import Islet

Window {
    id: root

    // Espaço máximo que a pílula pode ocupar.
    width: 480
    height: 150
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    // O main.cpp configura o layer-shell e só então mostra a janela.
    visible: false

    // Só a área da pílula aceita cliques; o resto da janela deixa passar.
    InputMask {
        window: root
        rect: Qt.rect(pill.x, pill.y, pill.width, pill.height)
    }

    property bool expanded: false

    // Ângulo do disco (graus). Fica aqui, e não em cada capa, para a rotação
    // continuar de onde parou ao pausar e ao trocar de tamanho, sem saltos.
    property real discAngle: 0
    readonly property real discSecondsPerTurn: 10

    // Relógio único das animações contínuas (disco e barrinhas). Animar "a cada
    // quadro da tela" (60/s) deixava a ilha em ~7% de CPU tocando; a 25/s um
    // disco lento e umas barrinhas não perdem nada e gastam menos. O tempo usa o
    // relógio real, então a velocidade não muda se algum quadro atrasar.
    property real phase: 0   // segundos "dançando", só para as barrinhas
    Timer {
        interval: 40
        repeat: true
        running: mpris.playing
        property double last: 0
        onRunningChanged: last = Date.now()
        onTriggered: {
            const now = Date.now()
            const dt = (now - last) / 1000
            last = now
            root.discAngle = (root.discAngle + dt * 360 / root.discSecondsPerTurn) % 360
            root.phase += dt
        }
    }

    // Quando verdadeiro, a barra de volume ocupa o lugar dos botões.
    property bool volumeMode: false
    onExpandedChanged: if (!expanded) volumeMode = false
    property string lastTitle: ""

    Mpris {
        id: mpris
        onChanged: {
            if (!hasPlayer) {
                root.expanded = false
                root.lastTitle = ""   // quando algo voltar a tocar, a ilha "espia" de novo
            } else if (title !== root.lastTitle) {
                // Faixa nova: abre um instante para mostrar o que começou.
                root.lastTitle = title
                root.expanded = true
                collapseTimer.interval = 4000   // espiar: fica 4 s se ninguém mexer
                collapseTimer.restart()
            }
        }
    }

    // Recolhe a pílula. O intervalo muda conforme o motivo (veja o uso abaixo).
    Timer {
        id: collapseTimer
        interval: 1000
        onTriggered: if (!hover.hovered) root.expanded = false
    }

    // 83 -> "1:23"
    function formatTime(totalSeconds) {
        const m = Math.floor(totalSeconds / 60)
        const sec = totalSeconds % 60
        return m + ":" + (sec < 10 ? "0" : "") + sec
    }

    Rectangle {
        id: pill

        x: (root.width - width) / 2
        y: 0
        width: !mpris.hasPlayer ? 0 : root.expanded ? 420 : 230
        height: !mpris.hasPlayer ? 0 : root.expanded ? 128 : 38
        radius: root.expanded ? 30 : height / 2
        color: "black"
        border.width: 1
        border.color: "#22ffffff"
        clip: true
        visible: width > 1

        Behavior on width  { NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
        Behavior on height { NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
        Behavior on radius { NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }

        // Mouse dentro por 1 s: expande. Mouse dentro: não recolhe.
        // Mouse fora: espera 1 s e recolhe.
        HoverHandler {
            id: hover
            onHoveredChanged: {
                if (hovered) {
                    collapseTimer.stop()
                    if (!root.expanded)
                        expandTimer.restart()
                } else {
                    expandTimer.stop()   // passou o mouse rápido: não expande
                    if (root.expanded) {
                        collapseTimer.interval = 1000
                        collapseTimer.restart()
                    }
                }
            }
        }

        Timer {
            id: expandTimer
            interval: 1000
            onTriggered: if (hover.hovered) root.expanded = true
        }

        // Clique em qualquer lugar da pílula alterna entre compacta e expandida.
        // Os botões ficam por cima e capturam o clique antes.
        MouseArea {
            anchors.fill: parent
            // Com o mouse em cima, o timer não corre; ao sair, o HoverHandler cuida.
            onClicked: root.expanded = !root.expanded
        }

        // ---- Visual compacto -------------------------------------------
        Item {
            anchors.fill: parent
            opacity: root.expanded ? 0 : 1
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 180 } }

            ArtImage {
                id: smallArt
                width: 24
                height: 24
                radius: 12
                disc: true
                rotation: root.discAngle
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                source: mpris.artUrl
            }

            Text {
                anchors.left: smallArt.right
                anchors.leftMargin: 10
                anchors.right: bars.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                text: mpris.title
                color: "white"
                font.pixelSize: 13
                elide: Text.ElideRight
            }

            // Barrinhas que dançam enquanto toca.
            Row {
                id: bars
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
                        color: "#1ed760"
                        anchors.verticalCenter: parent.verticalCenter

                        // Cada barra tem um ritmo um pouco diferente (ciclo de 0,56 s + 0,14 s por barra).
                        // Pausado, volta ao repouso suavemente.
                        height: mpris.playing
                                ? 4 + 10 * (0.5 + 0.5 * Math.sin(root.phase * 2 * Math.PI / (0.56 + 0.14 * index)))
                                : 4
                        Behavior on height {
                            enabled: !mpris.playing
                            NumberAnimation { duration: 200 }
                        }
                    }
                }
            }
        }

        // ---- Visual expandido ------------------------------------------
        Item {
            anchors.fill: parent
            opacity: root.expanded ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: 220 } }

            ArtImage {
                id: bigArt
                width: 96
                height: 96
                radius: 48
                disc: true
                rotation: root.discAngle
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.top: parent.top
                anchors.topMargin: 16
                source: mpris.artUrl
            }

            Column {
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 20
                anchors.top: parent.top
                anchors.topMargin: 16
                spacing: 2

                Text {
                    width: parent.width
                    text: mpris.title
                    color: "white"
                    font.pixelSize: 16
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: mpris.artist
                    visible: text !== ""   // sem artista, a linha some (o Column fecha o espaço)
                    color: "#a0a0a8"
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }

            // Barra de progresso.
            Rectangle {
                id: track
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 20
                y: 62
                height: 4
                radius: 2
                color: "#33ffffff"

                Rectangle {
                    width: track.width * mpris.progress
                    height: parent.height
                    radius: 2
                    color: "white"
                    // Só anima com a pílula aberta: uma animação escondida ainda mantém a tela
                    // redesenhando e custava ~3 pontos de CPU com a pílula compacta.
                    Behavior on width { enabled: root.expanded; NumberAnimation { duration: 900 } }
                }
            }

            // Tempo decorrido (esquerda) e total (direita). Só aparecem quando o
            // player informa; alguns (como páginas web) não informam.
            Text {
                anchors.left: track.left
                y: 70
                color: "#a0a0a8"
                font.pixelSize: 11
                font.features: { "tnum": 1 }   // dígitos de mesma largura: o texto não "dança"
                visible: mpris.positionSeconds > 0 || mpris.lengthSeconds > 0
                text: root.formatTime(mpris.positionSeconds)
            }
            Text {
                anchors.right: track.right
                y: 70
                color: "#a0a0a8"
                font.pixelSize: 11
                font.features: { "tnum": 1 }
                visible: mpris.lengthSeconds > 0
                text: root.formatTime(mpris.lengthSeconds)
            }

            // Botões: anterior, tocar/pausar, próxima.
            Row {
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 58          // deixa espaço para o botão de volume
                y: 90
                opacity: root.volumeMode ? 0 : 1
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 150 } }
                height: 30
                spacing: 28
                // Centraliza o conjunto na coluna.
                leftPadding: (width - (3 * 30 + 2 * 28)) / 2

                Repeater {
                    model: [
                        { glyph: "⏮", action: "previous" },
                        { glyph: "", action: "playPause" },
                        { glyph: "⏭", action: "next" }
                    ]
                    Text {
                        required property var modelData
                        width: 30
                        height: 30
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        color: "white"
                        font.pixelSize: 22
                        text: modelData.action === "playPause" ? (mpris.playing ? "⏸" : "▶") : modelData.glyph

                        MouseArea {
                            anchors.fill: parent
                            onClicked: mpris[modelData.action]()
                        }
                    }
                }
            }

            // Botão de volume: alterna entre os botões e a barra de volume.
            // Só aparece se o player deixa controlar o volume.
            Item {
                id: volumeButton
                width: 30
                height: 30
                anchors.right: parent.right
                anchors.rightMargin: 20
                y: 90
                visible: mpris.volume >= 0

                VolumeIcon {
                    anchors.centerIn: parent
                    level: mpris.volume
                    color: root.volumeMode ? "#1ed760" : "white"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.volumeMode = !root.volumeMode
                }
            }

            // Barra de volume (arrastar ou clicar).
            Item {
                id: volumeRow
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 58
                y: 90
                height: 30
                opacity: root.volumeMode ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: 150 } }

                readonly property real value: Math.max(0, mpris.volume)

                Rectangle {
                    id: volumeTrack
                    anchors.left: parent.left
                    anchors.right: percent.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    height: 4
                    radius: 2
                    color: "#33ffffff"

                    Rectangle {
                        width: volumeTrack.width * volumeRow.value
                        height: parent.height
                        radius: 2
                        color: "white"
                    }
                    Rectangle {
                        width: 12
                        height: 12
                        radius: 6
                        color: "white"
                        anchors.verticalCenter: parent.verticalCenter
                        x: volumeTrack.width * volumeRow.value - width / 2
                    }
                }

                Text {
                    id: percent
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 34
                    horizontalAlignment: Text.AlignRight
                    color: "#a0a0a8"
                    font.pixelSize: 12
                    font.features: { "tnum": 1 }
                    text: Math.round(volumeRow.value * 100) + "%"
                }

                // Área de toque mais alta que a barra (4 px é difícil de acertar).
                MouseArea {
                    anchors.left: volumeTrack.left
                    anchors.right: volumeTrack.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: -8
                    anchors.rightMargin: -8
                    height: parent.height

                    function setFrom(mouseX) {
                        // mouseX é relativo a esta área; a barra começa 8 px depois.
                        mpris.setVolume((mouseX - 8) / volumeTrack.width)
                    }
                    onPressed: mouse => setFrom(mouse.x)
                    onPositionChanged: mouse => { if (pressed) setFrom(mouse.x) }
                }
            }
        }
    }
}

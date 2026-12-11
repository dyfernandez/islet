// SPDX-License-Identifier: GPL-3.0-or-later
//
// O player expandido: capa, título, progresso, botões, volume e a lista de avisos recentes.
// Só desenha; o que toca vem do Mpris (src/sources/mpris.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    property bool expanded: false
    required property var player             // o Mpris
    required property var battery            // a PhoneBattery
    property real discAngle: 0
    property bool volumeMode: false          // a barra de volume ocupa o lugar dos botões
    required property var recent             // o History (avisos recentes)
    property bool historyOpen: false
    property bool replyActive: false
    signal volumeModeToggled()
    signal historyOpenRequested()
    signal replyRequested(var notification)

    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(220); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    Item {
        id: mediaPane
        anchors.fill: parent
        visible: view.player.hasPlayer

        // Linha de status: bateria do celular (só se o KDE Connect informou) e engrenagem,
        // no mesmo alinhamento. A engrenagem abre o painel de configurações.
        Row {
            id: statusRow
            anchors.right: parent.right
            anchors.rightMargin: 16
            y: 16
            height: 24
            spacing: 10

            Row {
                id: batteryChip
                visible: view.battery.charge >= 0
                spacing: 4
                anchors.verticalCenter: parent.verticalCenter
                readonly property bool low: view.battery.charge <= 15 && !view.battery.charging
                readonly property color tone: low ? Theme.red : Theme.textSecondary
                Icon {
                    name: view.battery.charging ? "battery-charging" : batteryChip.low ? "battery-warning" : "device-mobile"
                    tint: batteryChip.tone
                    size: 16
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: view.battery.charge + "%"
                    color: batteryChip.tone
                    font.pixelSize: 13
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            Icon {
                id: gearButton
                name: "gear"
                size: 18
                tint: gearArea.containsMouse ? Theme.text : Theme.textSecondary
                anchors.verticalCenter: parent.verticalCenter
                MouseArea {
                    id: gearArea
                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.open()
                }
            }
        }

    ArtImage {
        id: bigArt
        width: 104
        height: 104
        radius: 52
        disc: true
        rotation: view.discAngle
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.top: parent.top
        anchors.topMargin: 12
        source: view.player.artUrl
    }

    Column {
        anchors.left: bigArt.right
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.rightMargin: statusRow.width + 28   // a linha de status fica à direita do título
        anchors.top: parent.top
        anchors.topMargin: 16
        spacing: 2

        MarqueeText {
            width: parent.width
            text: view.player.title
            color: "white"
            pixelSize: 16
            bold: true
            active: view.expanded
        }
        Text {
            width: parent.width
            text: view.player.artist
            visible: text !== ""   // sem artista, a linha some (o Column fecha o espaço)
            color: Theme.textSecondary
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
        height: 5
        radius: 2.5
        color: Theme.track

        Rectangle {
            width: track.width * view.player.progress
            height: parent.height
            radius: 2.5
            color: "white"
            // Só anima com a pílula aberta: uma animação escondida ainda mantém a tela
            // redesenhando e custava ~3 pontos de CPU com a pílula compacta.
            Behavior on width { enabled: view.expanded; NumberAnimation { duration: 900 } }
        }
    }

    // Tempo decorrido (esquerda) e total (direita). Só aparecem quando o
    // player informa; alguns (como páginas web) não informam.
    Text {
        anchors.left: track.left
        y: 71
        color: Theme.textSecondary
        font.pixelSize: 12
        font.features: { "tnum": 1 }   // dígitos de mesma largura: o texto não "dança"
        visible: view.player.positionSeconds > 0 || view.player.lengthSeconds > 0
        text: TimeFormat.clock(view.player.positionSeconds)
    }
    Text {
        anchors.right: track.right
        y: 71
        color: Theme.textSecondary
        font.pixelSize: 12
        font.features: { "tnum": 1 }
        visible: view.player.lengthSeconds > 0
        // Tempo que falta (como no iPhone); se a posição passar do total, mostra zero.
        text: "\u2212" + TimeFormat.clock(Math.max(0, view.player.lengthSeconds - view.player.positionSeconds))
    }

    // Botões: anterior, tocar/pausar, próxima.
    Row {
        anchors.left: bigArt.right
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.rightMargin: 58          // deixa espaço para o botão de volume
        y: 90
        opacity: view.volumeMode ? 0 : 1
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: motion.duration(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }
        height: 30
        spacing: 28
        // Centraliza o conjunto na coluna.
        leftPadding: (width - (3 * 30 + 2 * 28)) / 2

        Repeater {
            model: ["previous", "playPause", "next"]
            Item {
                required property string modelData
                width: 30
                height: 30

                Icon {
                    anchors.centerIn: parent
                    size: parent.modelData === "playPause" ? 30 : 24
                    name: parent.modelData === "previous" ? "skip-back-fill"
                          : parent.modelData === "next" ? "skip-forward-fill"
                          : view.player.playing ? "pause-fill" : "play-fill"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: view.player[parent.modelData]()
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
        visible: view.player.volume >= 0

        VolumeIcon {
            anchors.centerIn: parent
            level: view.player.volume
            color: view.volumeMode ? Theme.green : "white"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: view.volumeModeToggled()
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
        opacity: view.volumeMode ? 1 : 0
        visible: opacity > 0
        Behavior on opacity { NumberAnimation { duration: motion.duration(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

        readonly property real value: Math.max(0, view.player.volume)

        Rectangle {
            id: volumeTrack
            anchors.left: parent.left
            anchors.right: percent.left
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            height: 4
            radius: 2
            color: Theme.track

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
            color: Theme.textSecondary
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
                view.player.setVolume((mouseX - 8) / volumeTrack.width)
            }
            onPressed: mouse => setFrom(mouse.x)
            onPositionChanged: mouse => { if (pressed) setFrom(mouse.x) }
        }
    }

    }

    // Notificações recentes: fechado mostra só a mais nova, com "+N" para as
    // outras; um clique abre a lista (até 5). Clicar numa linha a dispensa.
    HistoryList {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.rightMargin: 16
        y: view.player.hasPlayer ? 132 : 10
        entries: view.recent
        open: view.historyOpen
        replyActive: view.replyActive
        onOpenRequested: view.historyOpenRequested()
        onReplyRequested: n => view.replyRequested(n)
    }
}

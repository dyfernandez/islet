// SPDX-License-Identifier: GPL-3.0-or-later
//
// O cartão de aviso e de chamada (400 x 76, raio 28, padding 14): ícone do app ou avatar,
// "App · agora", título e texto, e à direita o botão Responder (mensagens do celular) e o ✕, ou
// o círculo vermelho da chamada. Só desenha; o que fazer com os cliques fica com quem usa
// (sinais abaixo), e qual aviso aparece é do NotificationFlow (src/core/notificationflow.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    property var notification: null          // { app, icon, title, body, reply, kind } ou null
    property bool replyActive: false         // a resposta já está aberta: esconde o botão Responder
    readonly property bool canReply: notification !== null && notification.reply !== null
    readonly property string kind: notification && notification.kind ? notification.kind : ""
    readonly property bool isCall: kind === "call"
    // Bateria baixa: laranja a 20%, vermelho a 10% (a cor vem do nível, não da animação).
    readonly property color batteryTone: notification && notification.level !== undefined && notification.level >= 0
                                         && notification.level <= 10 ? Theme.red : Theme.orange
    readonly property bool isPerson: kind === "call" || kind === "missed"   // avatar redondo com inicial
    readonly property string title: notification ? notification.title : ""
    // Código de verificação no texto (só em aviso comum): vira o botão "Copiar".
    readonly property string code: notification && kind === "" ? VerificationCode.find(notification.title + "\n" + notification.body) : ""
    // Link no texto (só em aviso comum e sem código): vira o botão "Abrir", com o domínio à vista.
    readonly property string link: notification && kind === "" && code === "" ? LinkExtractor.find(notification.title + "\n" + notification.body) : ""
    property bool copied: false               // mostra "Copiado" por um instante depois do clique
    onNotificationChanged: copied = false
    signal activated()                        // clicou no cartão
    signal replyRequested()
    signal dismissRequested()

    height: 76
    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

    MouseArea {
        anchors.fill: parent
        onClicked: view.activated()
    }

    // ---- Ícone do app, ou avatar de quem ligou --------------------------------------
    Rectangle {
        id: iconBox
        width: 48
        height: 48
        radius: view.isPerson ? 24 : Theme.radiusIcon
        color: view.isPerson ? Theme.trackColor
               : view.kind === "battery" ? view.batteryTone : Theme.surfaceInner2
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4 - 2
        anchors.verticalCenter: parent.verticalCenter

        // Reserva enquanto não há ícone (ou ele não existe no tema).
        Icon {
            anchors.centerIn: parent
            name: view.kind === "battery" ? "battery-low" : view.isPerson ? "phone-incoming" : "bell"
            filled: view.kind !== "battery"
            animation: view.shown && view.kind === "battery" ? "pulse" : "none"
            color: Theme.text
            size: view.kind === "battery" ? 28 : 24
            visible: appIcon.status !== Image.Ready && !initial.visible
        }
        Text {
            id: initial
            anchors.centerIn: parent
            visible: view.isPerson && /^[A-Za-zÀ-ÿ]/.test(view.title)
            text: view.title.charAt(0).toUpperCase()
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
        }
        Image {
            id: appIcon
            anchors.fill: parent
            anchors.margins: 4
            source: view.notification && !view.isPerson ? view.notification.icon : ""
            sourceSize: Qt.size(96, 96)
            fillMode: Image.PreserveAspectFit
            asynchronous: false   // ícone do tema: tem que carregar na thread principal
        }
    }

    // ---- Ações à direita ---------------------------------------------------------------
    Row {
        id: actions
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4 - 2
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.space2

        // Código de verificação: copia na hora. Se a mensagem também aceita resposta, o botão
        // fica só com o ícone, para o texto do aviso não ficar espremido.
        Rectangle {
            id: copyButton
            visible: view.code !== ""
            readonly property bool compact: view.canReply && !view.replyActive
            height: 32
            width: compact ? 32 : copyRow.implicitWidth + 28
            radius: 16
            color: copyArea.pressed ? Qt.darker(base, 1.2) : base
            readonly property color base: compact ? Theme.surfaceInner2 : Theme.replyBlue
            anchors.verticalCenter: parent.verticalCenter
            Row {
                id: copyRow
                anchors.centerIn: parent
                spacing: 6
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: view.copied ? "check" : "copy"
                    size: 14
                    color: copyButton.compact ? Theme.text : "white"
                }
                Text {
                    visible: !copyButton.compact
                    anchors.verticalCenter: parent.verticalCenter
                    text: view.copied ? "Copiado" : "Copiar " + view.code
                    color: "white"
                    font.pixelSize: Theme.fontSecondary
                    font.weight: Font.DemiBold
                    font.features: { "tnum": 1 }
                }
            }
            MouseArea {
                id: copyArea
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    Clipboard.copy(view.code)
                    view.copied = true
                    copiedReset.restart()
                }
            }
            Timer {
                id: copiedReset
                interval: 1500
                onTriggered: view.copied = false
            }
        }

        // Link: abre no navegador padrão só com o clique. Mostra o domínio de verdade (em
        // punycode se for sósia) para o usuário ver para onde vai; só o ícone se há "Responder".
        Rectangle {
            id: linkButton
            visible: view.link !== ""
            readonly property bool compact: view.canReply && !view.replyActive
            height: 32
            width: compact ? 32 : linkRow.implicitWidth + 28
            radius: 16
            color: linkArea.pressed ? Qt.darker(base, 1.2) : base
            readonly property color base: compact ? Theme.surfaceInner2 : Theme.replyBlue
            anchors.verticalCenter: parent.verticalCenter
            Row {
                id: linkRow
                anchors.centerIn: parent
                spacing: 6
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: "external-link"
                    size: 14
                    color: linkButton.compact ? Theme.text : "white"
                }
                // "Abrir" fica parado; só o domínio rola quando não cabe (como o título da música).
                Text {
                    visible: !linkButton.compact
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Abrir"
                    color: "white"
                    font.pixelSize: Theme.fontSecondary
                    font.weight: Font.DemiBold
                }
                MarqueeText {
                    visible: !linkButton.compact
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(textWidth, 96)
                    text: LinkExtractor.host(view.link)
                    color: Qt.rgba(1, 1, 1, 0.8)
                    pixelSize: Theme.fontSecondary
                    bold: true
                    // Parado quando o movimento está desligado ou reduzido (e nos quadros de teste).
                    active: view.shown && motion.scale > 0 && !motion.reduce
                }
            }
            MouseArea {
                id: linkArea
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: LinkOpener.open(view.link)
            }
        }

        // Mensagem do celular que aceita resposta: o botão com texto.
        Rectangle {
            visible: view.canReply && !view.replyActive
            height: 32
            width: replyLabel.implicitWidth + 28
            radius: 16
            color: replyArea.pressed ? Qt.darker(Theme.replyBlue, 1.2) : Theme.replyBlue
            anchors.verticalCenter: parent.verticalCenter
            Text {
                id: replyLabel
                anchors.centerIn: parent
                text: "Responder"
                color: "white"
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.DemiBold
            }
            MouseArea {
                id: replyArea
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: view.replyRequested()
            }
        }

        // Chamada tocando: só avisa (o KDE Connect não atende nem recusa).
        Rectangle {
            visible: view.isCall
            width: 40
            height: 40
            radius: 20
            color: Theme.red
            anchors.verticalCenter: parent.verticalCenter
            Icon {
                anchors.centerIn: parent
                name: "phone-incoming"
                filled: true
                animation: view.shown && view.isCall ? "ring" : "none"   // só enquanto toca
                size: 20
                color: "white"
            }
        }

        // Dispensar.
        Rectangle {
            visible: !view.isCall
            width: 32
            height: 32
            radius: 16
            color: closeArea.pressed ? Theme.trackColor : Theme.surfaceInner2
            anchors.verticalCenter: parent.verticalCenter
            Icon {
                anchors.centerIn: parent
                name: "close"
                color: Theme.textSecondary
                size: 12
            }
            MouseArea {
                id: closeArea
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: view.dismissRequested()
            }
        }
    }

    // ---- Texto -----------------------------------------------------------------------------
    Column {
        anchors.left: iconBox.right
        anchors.leftMargin: Theme.space3
        anchors.right: actions.left
        anchors.rightMargin: Theme.space3
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            width: parent.width
            // Chamada: "CHAMADA RECEBIDA" em vermelho. Aviso comum: "App · agora".
            text: view.isPerson ? (view.notification ? view.notification.app.toUpperCase() : "")
                  : view.notification && view.notification.app !== "" ? view.notification.app + " · agora" : "agora"
            color: view.isPerson ? Theme.red : Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            font.weight: view.isPerson ? Font.DemiBold : Font.Medium
            font.letterSpacing: view.isPerson ? 0.4 : 0.2
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: view.title
            visible: text !== ""
            color: Theme.text
            font.pixelSize: view.isPerson ? Theme.fontTitle : 15
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: view.notification ? view.notification.body : ""
            visible: text !== ""
            color: view.isPerson ? Theme.textSecondary : Theme.textBody
            font.pixelSize: Theme.fontSecondary
            font.features: { "tnum": 1 }
            maximumLineCount: 1
            elide: Text.ElideRight
        }
    }
}

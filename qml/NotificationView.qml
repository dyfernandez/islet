// SPDX-License-Identifier: GPL-3.0-or-later
//
// O cartão de aviso e de chamada (400 x 76, raio 28, padding 14): ícone do app ou avatar,
// "App · agora", título e texto, e à direita os botões (Copiar, Abrir, Responder) e o ✕, ou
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
    // Chamada de número fora dos contatos (o título é o próprio número): vira o botão "Pesquisar".
    readonly property string searchUrl: isPerson ? PhoneNumber.searchUrl(title) : ""
    signal activated()                        // clicou no cartão
    signal replyRequested()
    signal dismissRequested()
    signal snoozeRequested()                  // "lembrar em 1 h"

    height: 76
    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

    HoverHandler { id: cardHover }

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

        // Código de verificação, link e resposta: o botão fica só com o ícone quando há mais de
        // um (aviso que aceita resposta), para o texto do aviso não ficar espremido.
        CopyButton {
            visible: view.code !== ""
            code: view.code
            compact: view.canReply && !view.replyActive
            anchors.verticalCenter: parent.verticalCenter
        }
        LinkButton {
            // Com a resposta aberta o cartão da mensagem já tem o seu botão Abrir (ReplyField).
            visible: view.link !== "" && !view.replyActive
            link: view.link
            active: view.shown
            compact: view.canReply && !view.replyActive
            anchors.verticalCenter: parent.verticalCenter
        }
        // Número desconhecido: pesquisa na web só com o clique.
        ActionPill {
            visible: view.searchUrl !== ""
            anchors.verticalCenter: parent.verticalCenter
            onClicked: LinkOpener.open(view.searchUrl)
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: "search"
                size: 14
                color: "white"
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: "Pesquisar"
                color: "white"
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.DemiBold
            }
        }
        // Mensagem do celular que aceita resposta.
        ActionPill {
            visible: view.canReply && !view.replyActive
            anchors.verticalCenter: parent.verticalCenter
            onClicked: view.replyRequested()
            Text {
                text: "Responder"
                color: "white"
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.DemiBold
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

        // Adiar 1 h (só aviso comum e mensagem; chamada e bateria não).
        Rectangle {
            // Só com o mouse no cartão: sempre à vista, ele espremia o texto.
            visible: view.kind === "" && !view.replyActive && cardHover.hovered
            width: 32
            height: 32
            radius: 16
            color: snoozeArea.pressed ? Theme.trackColor : Theme.surfaceInner2
            anchors.verticalCenter: parent.verticalCenter
            Icon { anchors.centerIn: parent; name: "snooze"; color: Theme.textSecondary; size: 14 }
            MouseArea {
                id: snoozeArea
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: view.snoozeRequested()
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

// SPDX-License-Identifier: GPL-3.0-or-later
//
// O cartão de aviso (e de chamada recebida): ícone, app, título e texto, com os botões de
// responder e dispensar quando é uma mensagem do celular. Só desenha; o que fazer com os
// cliques fica com quem usa (sinais abaixo), e qual aviso aparece é do NotificationFlow.
import QtQuick

Item {
    id: view

    property bool shown: false
    property var notification: null          // { app, icon, title, body, reply, kind } ou null
    property bool replyActive: false         // a resposta já está aberta: esconde o atalho
    readonly property bool canReply: notification !== null && notification.reply !== null
    signal activated()                        // clicou no cartão
    signal replyRequested()
    signal dismissRequested()

    height: 92
    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(220); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    MouseArea {
        anchors.fill: parent
        onClicked: view.activated()
    }

    Rectangle {
        id: popCloseBtn
        visible: view.canReply
        width: 28
        height: 28
        radius: 14
        color: Theme.fill
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.top: parent.top
        anchors.topMargin: 52
        z: 2
        Icon {
            anchors.centerIn: parent
            name: "x-bold"
            tint: Theme.textSecondary
            size: 12
        }
        MouseArea {
            anchors.fill: parent
            onClicked: view.dismissRequested()
        }
    }

    // Responder (só mensagens do celular que aceitam resposta).
    Rectangle {
        id: popReplyBtn
        visible: view.canReply
                 && !reply.active
        width: 28
        height: 28
        radius: 14
        color: Theme.fill
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.top: parent.top
        anchors.topMargin: 10
        z: 2
        Icon {
            anchors.centerIn: parent
            name: "arrow-bend-up-left-bold"
            size: 15
        }
        MouseArea {
            anchors.fill: parent
            onClicked: view.replyRequested()
        }
    }

    Rectangle {
        id: notifIconBox
        width: 48
        height: 48
        radius: 12
        color: Theme.fill
        anchors.left: parent.left
        anchors.leftMargin: 18
        anchors.verticalCenter: parent.verticalCenter

        // Reserva enquanto não há ícone (ou ele não existe no tema).
        Icon {
            anchors.centerIn: parent
            readonly property string kind: view.notification && view.notification.kind ? view.notification.kind : ""
            name: kind === "battery" ? "battery-warning" : kind ? "phone-incoming-fill" : "bell-fill"
            tint: kind ? Theme.red : Theme.text
            size: kind ? 28 : 24
            visible: notifIcon.status !== Image.Ready
        }
        Image {
            id: notifIcon
            anchors.fill: parent
            anchors.margins: 4
            source: view.notification ? view.notification.icon : ""
            sourceSize: Qt.size(96, 96)
            fillMode: Image.PreserveAspectFit
            asynchronous: false   // ícone do tema: tem que carregar na thread principal
        }
    }

    Column {
        anchors.left: notifIconBox.right
        anchors.leftMargin: 14
        anchors.right: parent.right
        anchors.rightMargin: popCloseBtn.visible ? 52 : 20
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            width: parent.width
            text: view.notification ? view.notification.app : ""
            visible: text !== ""
            color: Theme.textSecondary
            font.pixelSize: 12
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: view.notification ? view.notification.title : ""
            visible: text !== ""
            color: "white"
            font.pixelSize: 15
            font.bold: true
            elide: Text.ElideRight
        }
        Text {
            width: parent.width
            text: view.notification ? view.notification.body : ""
            visible: text !== ""
            color: Theme.text
            font.pixelSize: 13
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }
}

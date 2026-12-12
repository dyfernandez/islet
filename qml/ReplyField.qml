// SPDX-License-Identifier: GPL-3.0-or-later
//
// O campo de resposta: a mensagem inteira que está sendo respondida (rola se for grande) e a
// barra de texto na base da pílula. Só desenha; quem decide abrir, enviar e fechar é a
// ReplySession (src/core/replysession.h), que chega pela propriedade `session`.
import QtQuick

Item {
    id: root

    required property var session                   // a ReplySession
    property var quickReplies: []                   // respostas prontas (Config), um clique envia
    readonly property alias previewHeight: preview.height
    // Altura que a fileira de respostas prontas acrescenta à pílula (0 sem elas).
    readonly property int quickExtra: quick.visible ? quick.height + Theme.space2 : 0
    // Link na mensagem que está sendo respondida: o texto do cartão não é clicável, então ele
    // ganha o mesmo botão "Abrir" do aviso (abre só com o clique).
    readonly property string link: session.active ? LinkExtractor.find(session.target.body) : ""
    signal sendRequested(string text)
    signal escaped()

    function focusInput() { input.forceActiveFocus() }

    // ---- Mensagem inteira que está sendo respondida -------------------
    // A linha da lista corta o texto com "…"; aqui dá pra ler tudo antes de responder, num
    // cartão interno (raio 16, padding 12). Mensagem muito grande rola com a roda do mouse.
    Rectangle {
        id: preview
        visible: session.active
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4
        anchors.bottom: quick.visible ? quick.top : bar.top
        anchors.bottomMargin: Theme.space2
        height: session.active ? Math.min(messageText.implicitHeight + 24 + (root.link !== "" ? 40 : 0), 190 + (root.link !== "" ? 40 : 0)) : 0
        radius: Theme.radiusInner
        color: Theme.surfaceInner

        Flickable {
            id: scroller
            anchors.fill: parent
            anchors.margins: Theme.space3
            anchors.bottomMargin: root.link !== "" ? Theme.space3 + 40 : Theme.space3
            contentWidth: width
            contentHeight: messageText.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            // Cada resposta nova começa lendo do topo da mensagem.
            Connections {
                target: session
                function onTargetChanged() { scroller.contentY = 0 }
            }
            Text {
                id: messageText
                width: scroller.width
                text: session.active ? session.target.body : ""
                color: Theme.textBody
                font.pixelSize: Theme.fontBody
                lineHeight: 1.2
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
            }
        }
    }

    LinkButton {
        visible: root.link !== ""
        link: root.link
        active: session.active
        anchors.right: preview.right
        anchors.rightMargin: Theme.space3
        anchors.bottom: preview.bottom
        anchors.bottomMargin: Theme.space3
    }

    // ---- Respostas prontas: um clique envia o texto, como o Enter ----------------------
    Row {
        id: quick
        visible: session.active && !session.sent && root.quickReplies.length > 0
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4
        anchors.bottom: bar.top
        anchors.bottomMargin: Theme.space2
        height: 30
        spacing: 6

        Repeater {
            model: root.quickReplies
            delegate: Rectangle {
                id: chip
                required property string modelData
                readonly property real room: (quick.width - quick.spacing * (root.quickReplies.length - 1)) / root.quickReplies.length
                width: Math.min(chipText.implicitWidth + 24, room)
                height: quick.height
                radius: height / 2
                color: chipArea.pressed ? Theme.trackColor : Theme.surfaceInner
                Text {
                    id: chipText
                    anchors.centerIn: parent
                    width: chip.width - 24
                    horizontalAlignment: Text.AlignHCenter
                    text: chip.modelData
                    color: Theme.text
                    font.pixelSize: Theme.fontSecondary
                    elide: Text.ElideRight
                }
                MouseArea {
                    id: chipArea
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.sendRequested(chip.modelData)
                }
            }
        }
    }

    // ---- Barra de resposta (base da pílula) -------------------------
    Rectangle {
        id: bar
        visible: session.active
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28
        height: 40
        radius: 20
        color: Theme.surfaceInner
        border.width: input.activeFocus ? 2 : 0
        border.color: Theme.replyBlue

        Text {
            id: hint
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text === "" && !session.sent
            text: session.active ? "Responder a " + session.target.title + "…" : ""
            color: Theme.textSecondary
            font.pixelSize: Theme.fontBody
            width: parent.width - 60
            elide: Text.ElideRight
        }

        TextInput {
            id: input
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: sendBtn.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            visible: !session.sent
            color: "white"
            font.pixelSize: Theme.fontBody
            selectionColor: "#44ffffff"
            clip: true
            onAccepted: root.sendRequested(text)
            Keys.onEscapePressed: root.escaped()
            onTextChanged: session.touch()
            // limpa o campo a cada resposta nova
            Connections {
                target: session
                function onTargetChanged() { input.text = "" }
            }
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            visible: session.sent
            text: "Enviado ✓"
            color: Theme.green
            font.pixelSize: 13
        }

        Rectangle {
            id: sendBtn
            visible: !session.sent
            width: 32
            height: 32
            radius: 16
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            color: input.text.trim() !== "" ? Theme.replyBlue : Theme.surfaceInner2
            Icon {
                anchors.centerIn: parent
                name: "arrow-up"
                size: 16
                color: input.text.trim() !== "" ? Theme.text : Theme.textSecondary
            }
            MouseArea {
                anchors.fill: parent
                onClicked: root.sendRequested(input.text)
            }
        }
    }

    // Dica das teclas, sob a barra.
    Text {
        visible: session.active && !session.sent
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: bar.bottom
        anchors.topMargin: Theme.space2
        text: "Enter envia · Esc cancela"
        color: Theme.textSecondary
        font.pixelSize: Theme.fontCaption
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
//
// O campo de resposta: a mensagem inteira que está sendo respondida (rola se for grande) e a
// barra de texto na base da pílula. Só desenha; quem decide abrir, enviar e fechar é a
// ReplySession (src/core/replysession.h), que chega pela propriedade `session`.
import QtQuick

Item {
    id: root

    required property var session                   // a ReplySession
    readonly property alias previewHeight: preview.height
    signal sendRequested(string text)
    signal escaped()

    function focusInput() { input.forceActiveFocus() }

    // ---- Mensagem inteira que está sendo respondida -------------------
    // A linha da lista corta o texto com "…"; aqui dá pra ler tudo antes de responder.
    // Mensagem muito grande rola com a roda do mouse.
    Flickable {
        id: preview
        visible: session.active
        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.bottom: bar.top
        anchors.bottomMargin: 10
        height: session.active ? Math.min(previewColumn.implicitHeight + 6, 190) : 0
        contentWidth: width
        contentHeight: previewColumn.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        topMargin: 4
        bottomMargin: 2
        // Cada resposta nova começa lendo do topo da mensagem.
        Connections {
            target: session
            function onTargetChanged() { preview.contentY = -preview.topMargin }
        }

        Column {
            id: previewColumn
            width: preview.width
            spacing: 2

            Text {
                width: parent.width
                text: session.active ? session.target.title : ""
                color: Theme.textSecondary
                font.pixelSize: 12
                font.bold: true
                elide: Text.ElideRight
            }
            Text {
                width: parent.width
                text: session.active ? session.target.body : ""
                color: Theme.text
                font.pixelSize: 14
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
            }
        }
    }

    // ---- Barra de resposta (base da pílula) -------------------------
    Rectangle {
        id: bar
        visible: session.active
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.rightMargin: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 12
        height: 34
        radius: 17
        color: Theme.fill
        border.width: 1
        border.color: input.activeFocus ? Theme.blue : Theme.hairline

        Text {
            id: hint
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            visible: input.text === "" && !session.sent
            text: session.active ? "Responder a " + session.target.title + "…" : ""
            color: Theme.textSecondary
            font.pixelSize: 13
            width: parent.width - 60
            elide: Text.ElideRight
        }

        TextInput {
            id: input
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.right: sendBtn.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            visible: !session.sent
            color: "white"
            font.pixelSize: 13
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
            width: 26
            height: 26
            radius: 13
            anchors.right: parent.right
            anchors.rightMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            color: input.text.trim() !== "" ? Theme.blue : Theme.fill
            Icon {
                anchors.centerIn: parent
                name: "arrow-up-bold"
                size: 14
                tint: input.text.trim() !== "" ? Theme.text : Theme.textSecondary
            }
            MouseArea {
                anchors.fill: parent
                onClicked: root.sendRequested(input.text)
            }
        }
    }
}

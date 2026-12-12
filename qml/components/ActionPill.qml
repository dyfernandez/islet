// SPDX-License-Identifier: GPL-3.0-or-later
//
// A cápsula de ação do cartão de aviso (Copiar, Abrir, Responder): 32 px de altura, azul, com o
// conteúdo dentro. No modo `compact` vira um círculo cinza só com o ícone, para o texto do aviso
// não ficar espremido quando há mais de um botão. Só desenha e avisa do clique.
import QtQuick

Rectangle {
    id: pill

    property bool compact: false
    // Cor boa para o texto e o ícone de dentro, já conforme o modo.
    readonly property color contentColor: compact ? Theme.text : "white"
    // O que vai dentro (ícone, texto): entra na Row abaixo.
    default property alias content: row.data
    signal clicked()

    readonly property color base: compact ? Theme.surfaceInner2 : Theme.replyBlue

    height: 32
    width: compact ? 32 : row.implicitWidth + 28
    radius: 16
    color: area.pressed ? Qt.darker(base, 1.2) : base

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 6
    }
    MouseArea {
        id: area
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: pill.clicked()
    }
}

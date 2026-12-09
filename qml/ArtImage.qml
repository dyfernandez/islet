// SPDX-License-Identifier: GPL-3.0-or-later
//
// Capa de álbum com cantos arredondados.

import QtQuick
import QtQuick.Effects

Item {
    id: root

    property alias source: image.source
    property real radius: 6
    // Disco: um furinho no centro, como um vinil.
    property bool disc: false

    // Bordas suaves quando o item está girando.
    antialiasing: true

    // Quadrado cinza enquanto não há capa.
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "#2a2a2e"
        visible: image.status !== Image.Ready
    }

    Image {
        id: image
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        // Limita o tamanho decodificado: capas de 3000 px não precisam ficar na memória.
        sourceSize.width: 256
        sourceSize.height: 256
        visible: false
    }

    // A máscara é um retângulo arredondado; o MultiEffect recorta a imagem nele.
    Item {
        id: mask
        anchors.fill: parent
        visible: false
        layer.enabled: true
        Rectangle {
            anchors.fill: parent
            radius: root.radius
        }
    }

    MultiEffect {
        anchors.fill: parent
        source: image
        maskEnabled: true
        maskSource: mask
        visible: image.status === Image.Ready
    }

    // O furo do disco.
    Rectangle {
        visible: root.disc
        anchors.centerIn: parent
        width: Math.max(4, parent.width * 0.17)
        height: width
        radius: width / 2
        color: "black"
        border.width: 1
        border.color: "#44ffffff"
    }
}

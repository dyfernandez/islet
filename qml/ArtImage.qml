// SPDX-License-Identifier: GPL-3.0-or-later
//
// Capa de álbum com cantos arredondados.

import QtQuick
import QtQuick.Effects

Item {
    id: root

    property alias source: image.source
    readonly property bool ready: image.status === Image.Ready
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
        maskThresholdMin: 0.5     // borda lisa: a máscara suaviza o recorte em vez de serrilhar
        maskSpreadAtMin: 1.0
        maskSource: mask
        visible: image.status === Image.Ready
    }

    // Anel branco do disco (a 26% da borda, como no DESIGN.md) e, no centro, o furo.
    Rectangle {
        visible: root.disc && root.width >= 40
        anchors.centerIn: parent
        width: parent.width * 0.48
        height: width
        radius: width / 2
        color: "transparent"
        border.width: Math.max(1.5, parent.width * 0.03)
        border.color: "#E6FFFFFF"
    }
    Rectangle {
        visible: root.disc
        anchors.centerIn: parent
        width: Math.max(4, parent.width * 0.125)
        height: width
        radius: width / 2
        color: "black"
        border.width: 1
        border.color: "#44ffffff"
    }
}

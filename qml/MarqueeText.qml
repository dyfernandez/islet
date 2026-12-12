// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick

// Texto de uma linha que rola em loop quando não cabe na largura.
// Cabendo, fica parado. A animação só roda se `active` e o texto estourar.
Item {
    id: marquee

    property string text: ""
    property color color: "white"
    property int pixelSize: 13
    property bool bold: false
    property bool active: true

    readonly property real textWidth: label.implicitWidth   // largura do texto inteiro, sem corte
    readonly property bool overflowing: label.implicitWidth > width
    readonly property real gap: 40

    implicitHeight: label.implicitHeight
    clip: true

    Text {
        id: label
        text: marquee.text
        color: marquee.color
        font.pixelSize: marquee.pixelSize
        font.bold: marquee.bold
        x: 0
    }

    // Segunda cópia, para o texto "emendar" no começo sem salto.
    Text {
        text: marquee.text
        color: marquee.color
        font.pixelSize: marquee.pixelSize
        font.bold: marquee.bold
        x: label.x + label.implicitWidth + marquee.gap
        visible: marquee.overflowing
    }

    SequentialAnimation {
        running: marquee.active && marquee.overflowing && marquee.visible
        loops: Animation.Infinite
        PauseAnimation { duration: 1500 }
        NumberAnimation {
            target: label
            property: "x"
            from: 0
            to: -(label.implicitWidth + marquee.gap)
            // ~40 px/s
            duration: (label.implicitWidth + marquee.gap) * 25
        }
        // Ao parar, o `x` volta a 0 (ver onRunningChanged abaixo).
    }

    onTextChanged: label.x = 0
    onActiveChanged: if (!active) label.x = 0
    onOverflowingChanged: if (!overflowing) label.x = 0
}

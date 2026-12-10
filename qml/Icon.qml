// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ícone Phosphor na cor pedida. A opacidade da cor vai para o item (o SVG leva só o RGB).

import QtQuick

Image {
    id: icon

    property string name
    property color tint: Theme.text
    property real size: 18

    function hex(v) { return ("0" + Math.round(v * 255).toString(16)).slice(-2) }

    width: size
    height: size
    // O dobro do tamanho: nítido em telas com escala.
    sourceSize: Qt.size(size * 2, size * 2)
    source: name === "" ? "" : "image://glyph/" + name + "?color=" + hex(tint.r) + hex(tint.g) + hex(tint.b)
    opacity: tint.a
    asynchronous: false
    smooth: true
    fillMode: Image.PreserveAspectFit
}

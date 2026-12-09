// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ícone de alto-falante desenhado em código. O número de "ondas" acompanha o
// volume; com volume zero aparece um X (mudo).

import QtQuick

Canvas {
    id: root

    property real level: 1.0          // 0.0 a 1.0
    property color color: "white"

    width: 22
    height: 22

    onLevelChanged: requestPaint()
    onColorChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        ctx.strokeStyle = color
        ctx.fillStyle = color
        ctx.lineWidth = 1.7
        ctx.lineCap = "round"

        // Corpo: caixinha + cone.
        ctx.beginPath()
        ctx.moveTo(3, 8)
        ctx.lineTo(7, 8)
        ctx.lineTo(12, 3.5)
        ctx.lineTo(12, 18.5)
        ctx.lineTo(7, 14)
        ctx.lineTo(3, 14)
        ctx.closePath()
        ctx.fill()

        if (level <= 0.001) {
            // Mudo: X ao lado do cone.
            ctx.beginPath()
            ctx.moveTo(15, 8);  ctx.lineTo(20, 14)
            ctx.moveTo(20, 8);  ctx.lineTo(15, 14)
            ctx.stroke()
            return
        }

        // Onda pequena sempre; a grande só acima de 50%.
        ctx.beginPath()
        ctx.arc(12, 11, 4.5, -Math.PI / 3.2, Math.PI / 3.2)
        ctx.stroke()
        if (level > 0.5) {
            ctx.beginPath()
            ctx.arc(12, 11, 8, -Math.PI / 3.2, Math.PI / 3.2)
            ctx.stroke()
        }
    }
}

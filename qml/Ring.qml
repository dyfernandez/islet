// SPDX-License-Identifier: GPL-3.0-or-later
//
// O anel do timer: contorno de retângulo arredondado que se esgota. Começa no topo,
// no centro, e vai no sentido horário; `progress` é a parte que ainda resta (1 a 0).

import QtQuick

Canvas {
    id: ring

    property real progress: 1
    property color color: Theme.orange
    property real lineWidth: 2.5
    property real cornerRadius: height / 2

    antialiasing: true
    onProgressChanged: requestPaint()
    onColorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onCornerRadiusChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        if (progress <= 0 || width < 4 || height < 4)
            return
        const inset = lineWidth / 2
        const w = width - lineWidth
        const h = height - lineWidth
        const r = Math.max(0, Math.min(cornerRadius - inset, w / 2, h / 2))
        const x0 = inset, y0 = inset, x1 = inset + w, y1 = inset + h
        const PI = Math.PI
        // O contorno em trechos, começando no topo, no centro, no sentido horário.
        const segs = [
            {l: x1 - r - width / 2, f: t => [width / 2 + t, y0], line: true},
            {l: PI * r / 2, arc: [x1 - r, y0 + r, -PI / 2]},
            {l: y1 - y0 - 2 * r, f: t => [x1, y0 + r + t], line: true},
            {l: PI * r / 2, arc: [x1 - r, y1 - r, 0]},
            {l: x1 - x0 - 2 * r, f: t => [x1 - r - t, y1], line: true},
            {l: PI * r / 2, arc: [x0 + r, y1 - r, PI / 2]},
            {l: y1 - y0 - 2 * r, f: t => [x0, y1 - r - t], line: true},
            {l: PI * r / 2, arc: [x0 + r, y0 + r, PI]},
            {l: width / 2 - x0 - r, f: t => [x0 + r + t, y0], line: true}
        ]
        const total = segs.reduce((n, g) => n + Math.max(0, g.l), 0)
        let left = total * Math.min(1, progress)

        ctx.lineWidth = lineWidth
        ctx.lineCap = "round"
        ctx.strokeStyle = color
        ctx.beginPath()
        ctx.moveTo(width / 2, y0)
        for (const g of segs) {
            if (left <= 0) break
            const used = Math.min(left, Math.max(0, g.l))
            if (g.line) {
                const p = g.f(used)
                ctx.lineTo(p[0], p[1])
            } else if (r > 0) {
                ctx.arc(g.arc[0], g.arc[1], r, g.arc[2], g.arc[2] + used / r)
            }
            left -= used
        }
        ctx.stroke()
    }
}

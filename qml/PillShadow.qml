// SPDX-License-Identifier: GPL-3.0-or-later
//
// A sombra da pílula, numa peça separada atrás dela. Com a sombra na própria pílula, qualquer
// coisa animando lá dentro (disco, barrinhas, título) refazia o desfoque a cada quadro. Aqui a
// peça só muda quando a pílula muda de tamanho, lugar ou aparição.
import QtQuick
import QtQuick.Effects

Rectangle {
    required property Rectangle target

    x: target.x
    y: target.y
    width: target.width
    height: target.height
    radius: target.radius
    color: target.color
    transformOrigin: target.transformOrigin
    scale: target.scale
    opacity: target.opacity
    visible: target.visible

    // Sombra da ilha: 0 10 30 .35 e 0 2 6 .25 do DESIGN.md, em uma só (a janela tem 40 px de
    // folga em volta para ela não ser cortada).
    layer.enabled: true
    layer.effect: MultiEffect {
        shadowEnabled: true
        shadowColor: "#000000"
        shadowOpacity: 0.45
        shadowBlur: 0.7
        shadowVerticalOffset: 8
    }
}

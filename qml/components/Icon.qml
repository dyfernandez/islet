// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ícone do Islet (conjunto em qml/icons/, regras em qml/icons/ICONS.md). É o único jeito de
// usar um ícone: ninguém monta o caminho do SVG na mão, e toda animação de ícone mora aqui.
//
//     Icon { name: "bell"; filled: ativo; size: 20; color: Theme.textSecondary }
//     Icon { name: "phone-incoming"; animation: "ring" }
//
// Tamanhos: 16 (chips), 20 (botões), 24 (cabeçalhos), 32 (destaque). A opacidade da cor vai
// para o item (o SVG leva só o RGB). `filled` pede a versão cheia (estado ativo); se o ícone
// não tiver, aparece o contorno.
//
// `animation` (padrão "none"; com "reduzir movimento" ligado, tudo vira "none"):
//   pulse  opacidade 100% > 55% > 100%, em loop (1200 ms)          battery-low, bluetooth
//   ring   balança ±12°, 2 vezes e pausa, em loop (1500 ms)        phone-incoming
//   shake  balança ±10° rápido, 3 vezes, uma vez só (450 ms)       timer, alarm
//   pop    escala 0 > 1,15 > 1, uma vez só (320 ms)                bolt, check
//   fillup bateria enche em 4 passos de 140 ms, uma vez só        battery-charging
//   blink  aparece e some, em loop (800 ms)                        record
// Movimento só onde pede atenção: no máximo um ícone animado por vez na ilha. O loop só roda
// enquanto o ícone está visível; os "uma vez só" começam quando ele aparece.

import QtQuick

Image {
    id: icon

    property string name
    property bool filled: false
    property color color: Theme.text
    property real size: 20
    property string animation: "none"

    function hex(v) { return ("0" + Math.round(v * 255).toString(16)).slice(-2) }

    // Animação valendo agora: só com o ícone à vista e sem "reduzir movimento".
    readonly property bool animating: animation !== "none" && visible && !motion.reduce

    // Valores que as animações mexem; parado, o ícone é idêntico ao estático.
    property real fade: 1
    property string frame: ""   // "fillup": o ícone da bateria do momento

    width: size
    height: size
    transformOrigin: Item.Center
    // O dobro do tamanho: nítido em telas com escala.
    sourceSize: Qt.size(size * 2, size * 2)
    source: (frame !== "" ? frame : name) === "" ? ""
            : "image://glyph/" + (filled ? "fill/" : "outline/") + (frame !== "" ? frame : name)
              + "?color=" + hex(color.r) + hex(color.g) + hex(color.b)
    opacity: color.a * fade
    asynchronous: false
    smooth: true
    fillMode: Image.PreserveAspectFit

    // Ao sair do estado, volta ao ícone parado.
    onAnimatingChanged: if (!animating) rest()
    onAnimationChanged: rest()
    function rest() { rotation = 0; scale = 1; fade = 1; frame = "" }

    SequentialAnimation {
        running: icon.animating && icon.animation === "pulse"
        loops: Animation.Infinite
        NumberAnimation { target: icon; property: "fade"; to: 0.55; duration: motion.duration(600); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "fade"; to: 1; duration: motion.duration(600); easing.type: Easing.InOutSine }
    }

    SequentialAnimation {
        running: icon.animating && icon.animation === "blink"
        loops: Animation.Infinite
        NumberAnimation { target: icon; property: "fade"; to: 0; duration: motion.duration(400); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "fade"; to: 1; duration: motion.duration(400); easing.type: Easing.InOutSine }
    }

    // Dois balanços de ±12° (800 ms) e uma pausa até fechar o ciclo de 1500 ms.
    SequentialAnimation {
        running: icon.animating && icon.animation === "ring"
        loops: Animation.Infinite
        NumberAnimation { target: icon; property: "rotation"; to: 12; duration: motion.duration(100); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: -12; duration: motion.duration(200); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: 12; duration: motion.duration(200); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: -12; duration: motion.duration(200); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: 0; duration: motion.duration(100); easing.type: Easing.InOutSine }
        PauseAnimation { duration: motion.duration(700) }
    }

    // Três balanços rápidos de ±10°, uma vez só.
    SequentialAnimation {
        running: icon.animating && icon.animation === "shake"
        NumberAnimation { target: icon; property: "rotation"; to: 10; duration: motion.duration(56); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: -10; duration: motion.duration(112); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: 10; duration: motion.duration(112); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: -10; duration: motion.duration(112); easing.type: Easing.InOutSine }
        NumberAnimation { target: icon; property: "rotation"; to: 0; duration: motion.duration(56); easing.type: Easing.InOutSine }
    }

    // Nasce de zero e passa um pouco do tamanho (1,15) antes de assentar.
    SequentialAnimation {
        running: icon.animating && icon.animation === "pop"
        PropertyAction { target: icon; property: "scale"; value: 0 }
        NumberAnimation { target: icon; property: "scale"; to: 1; duration: motion.duration(320); easing.type: Easing.OutBack; easing.overshoot: 2.5 }
    }

    // A bateria enche: vazia, 1, 3 e 5 barras (140 ms cada) e termina no ícone carregando.
    SequentialAnimation {
        running: icon.animating && icon.animation === "fillup"
        PropertyAction { target: icon; property: "frame"; value: "battery-empty" }
        PauseAnimation { duration: motion.duration(140) }
        PropertyAction { target: icon; property: "frame"; value: "battery-low" }
        PauseAnimation { duration: motion.duration(140) }
        PropertyAction { target: icon; property: "frame"; value: "battery-half" }
        PauseAnimation { duration: motion.duration(140) }
        PropertyAction { target: icon; property: "frame"; value: "battery-full" }
        PauseAnimation { duration: motion.duration(140) }
        PropertyAction { target: icon; property: "frame"; value: "" }
    }
}

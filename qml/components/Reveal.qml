// SPDX-License-Identifier: GPL-3.0-or-later
//
// A troca de conteúdo do morph (docs/DESIGN.md, "Movimento"): o que sai some depressa e sem
// atraso (140 ms); o que entra espera a forma crescer um pouco (30% do morph) e aparece em
// 260 ms. Com "reduzir movimento", vira um fade curto, sem espera. Cada view declara um:
//
//     Reveal { target: view; shown: view.shown }
//
// O blur do desenho original é opcional ("se pesar, só fade"): fica de fora para não manter
// uma textura por view na GPU.
import QtQuick

Item {
    id: reveal

    required property Item target
    property bool shown: false

    // Estado inicial sem animar (a view já nasce no estado certo).
    Component.onCompleted: target.opacity = shown ? 1 : 0

    onShownChanged: {
        if (shown) {
            exitAnim.stop()
            enterAnim.restart()
        } else {
            enterAnim.stop()
            exitAnim.restart()
        }
    }

    SequentialAnimation {
        id: enterAnim
        PauseAnimation { duration: motion.reduce ? 0 : motion.duration(Theme.morphMs * 0.3) }
        NumberAnimation {
            target: reveal.target
            property: "opacity"
            to: 1
            duration: motion.reduce ? motion.duration(0) : motion.duration(260)
            easing.type: Easing.OutCubic
        }
    }
    NumberAnimation {
        id: exitAnim
        target: reveal.target
        property: "opacity"
        to: 0
        duration: motion.reduce ? motion.duration(0) : motion.duration(140)
        easing.type: Easing.OutCubic
    }
}

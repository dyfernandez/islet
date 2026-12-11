// SPDX-License-Identifier: GPL-3.0-or-later
//
// O movimento do morph da ilha: 520 ms com mola leve (OutBack, overshoot 1,4), igual em
// largura, altura e raio para a forma crescer como uma peça só. Com "reduzir movimento",
// um trecho curto sem mola.
import QtQuick

NumberAnimation {
    duration: motion.duration(Theme.morphMs)
    easing.type: motion.reduce ? Easing.OutCubic : Easing.OutBack
    easing.overshoot: 1.4
}

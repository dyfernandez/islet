// SPDX-License-Identifier: GPL-3.0-or-later
//
// Cores e medidas do Islet (ver design/sistema.md). Valores das cores de sistema
// da Apple no modo escuro; um destaque por função.

pragma Singleton

import QtQuick

QtObject {
    // Superfície: cinza de sistema a 93 %: deixa passar um pouco da cor de trás, mas não o texto das janelas (a 86 % o texto aparecia através).
    readonly property color surface: Qt.rgba(28 / 255, 28 / 255, 30 / 255, 0.93)
    readonly property color hairline: "#22ffffff"
    readonly property color fill: "#29EBEBF5"        // botões e linhas internas
    readonly property color track: "#2EEBEBF5"       // trilhos de barra

    readonly property color text: "white"
    readonly property color textSecondary: "#99EBEBF5"   // 5,9:1 sobre a superfície
    // Terciário (30 %) só para decoração: 2,5:1, não serve para texto lido.

    readonly property color orange: "#FF9F0A"    // timer
    readonly property color green: "#30D158"     // música, bateria ok
    readonly property color red: "#FF453A"       // chamada, crítico, bateria baixa
    readonly property color blue: "#0A84FF"      // resposta, seleção
}

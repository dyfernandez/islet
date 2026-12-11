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
    readonly property color windowBackground: "#1C1C1E"   // janelas normais (painel): opaco
    readonly property color fill: "#29EBEBF5"        // botões e linhas internas
    readonly property color track: "#2EEBEBF5"       // trilhos de barra

    readonly property color text: "white"
    readonly property color textSecondary: "#99EBEBF5"   // 5,9:1 sobre a superfície
    // Terciário (30 %) só para decoração: 2,5:1, não serve para texto lido.

    readonly property color orange: "#FF9F0A"    // timer
    readonly property color green: "#30D158"     // música, bateria ok
    readonly property color red: "#FF453A"       // chamada, crítico, bateria baixa
    readonly property color blue: "#0A84FF"      // resposta, seleção

    // Movimento (ver design/sistema.md). ease-out forte para entrar, sair e crescer:
    // começa rápido, que é quando a pessoa está olhando. Nunca ease-in na interface.
    readonly property var easeOut: [0.23, 1, 0.32, 1, 1, 1]
    readonly property int enterMs: 280
    readonly property int exitMs: 200
    readonly property int morphMs: 280
    readonly property int fadeMs: 180

    // ---- Visual 2.0 (docs/DESIGN.md): tokens novos. Ainda não usados pelas telas; cada passo
    // do visual troca os valores antigos por estes. `surface` e `textSecondary` mudam de
    // valor nos passos 2 e 3, quando as telas passarem a usar o preto e o cinza novos.
    readonly property color surfaceNew: "#000000"         // ilha preta (vai substituir `surface`)
    readonly property color surfaceInner: "#1C1C1E"       // cartões e chips dentro da ilha
    readonly property color surfaceInner2: "#2C2C2E"      // botões dentro de cartões
    readonly property color trackColor: "#3A3A3C"         // trilho da barra de progresso
    readonly property color textSecondaryNew: "#A1A1A6"   // 7:1 sobre preto (vai substituir `textSecondary`)
    readonly property color textBody: "#E5E5EA"
    readonly property color replyBlue: "#0071E3"          // botão "Responder": 4,7:1 com texto branco

    // Raios concêntricos: raio interno = raio externo - espaçamento.
    readonly property int radiusIsland: 32    // expandida (player, Início)
    readonly property int radiusCard: 28      // notificação e chamada
    readonly property int radiusPill: 18      // compacta (altura 36 / 2)
    readonly property int radiusInner: 16     // cartão interno (32 - 16)
    readonly property int radiusIcon: 14      // ícone do app na notificação (28 - 14)

    // Espaçamento (grade de 4).
    readonly property int space1: 4
    readonly property int space2: 8
    readonly property int space3: 12
    readonly property int space4: 16
    readonly property int space6: 24

    // Tipografia (números sempre tabulares).
    readonly property int fontClock: 32       // 600, espaço entre letras -0,5
    readonly property int fontTitle: 17       // 600
    readonly property int fontBody: 14
    readonly property int fontSecondary: 13
    readonly property int fontCaption: 11
}

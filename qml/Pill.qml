// SPDX-License-Identifier: GPL-3.0-or-later
//
// A pílula: a cápsula preta que muda de tamanho e forma conforme o que a ilha mostra (aviso,
// Início, timer, player). Só decide tamanho, forma e animação de entrada e saída; o que
// aparece dentro são as views, e quando abrir ou recolher é do IslandCoordinator.
import QtQuick

Rectangle {
    id: pill

    // O que a ilha sabe do mundo; a pílula só escolhe o tamanho e a forma a partir disso.
    property bool notifying: false
    property bool homeOpen: false
    property bool timerAlert: false
    property bool expanded: false
    property bool timerActive: false          // há um timer rodando
    property bool hasPlayer: false
    property int historyCount: 0
    property string homeTrigger: "edge"
    property bool homeShowsNow: false
    property bool homeTimersShown: false
    property bool customTimerOpen: false      // o campo de "+ outro" está aberto no Início
    property string homeSection: ""           // linha de opções aberta no Início
    property int historyListHeight: 0          // altura da lista de recentes (fechada ou aberta)
    property int replyExtra: 0
    // Com a resposta aberta a lista de recentes some (a mensagem inteira já aparece no cartão da
    // resposta): empilhar player + lista + resposta passava dos 566 px da janela e cortava a barra.
    readonly property int listHeightShown: pill.replyExtra > 0 ? 0 : pill.historyListHeight
    readonly property alias hovered: hover.hovered
    signal hoverChanged(bool hovered)
    signal clicked()
    property bool gesturesOn: false           // quem usa liga e desliga (player tocando, sem aviso...)
    signal scrolled(int angleDelta)
    signal middleClicked()
    signal draggedDown()

    // O que fica dentro da pílula (as views) entra aqui.
    default property alias content: inner.data
    // Sem player, a ilha só aparece se houver notificação guardada: um sino com o
    // contador (e, aberta, só a lista).
    readonly property bool bellOnly: !pill.hasPlayer && pill.historyCount > 0
    // Presente = tem algo a mostrar. Ausente, a pílula mantém o tamanho compacto e some
    // por fade e escala (não encolhe até zero).
    // Pílula de repouso (opção A): uma cápsula pequena, só quando não há mais nada a mostrar.
    readonly property bool restOnly: pill.homeTrigger === "rest" && !pill.notifying && !pill.homeOpen
                                     && !pill.hasPlayer && !bellOnly && !pill.timerActive && !pill.timerAlert
    readonly property bool timerOnly: pill.timerActive && !pill.hasPlayer && !pill.notifying && !pill.homeOpen
    readonly property bool present: pill.notifying || pill.homeOpen || pill.timerAlert || pill.timerActive
                                    || pill.hasPlayer || bellOnly || restOnly
    width: pill.notifying ? 400
           : pill.homeOpen ? 408
           : pill.timerAlert ? 400
           : timerOnly && !pill.expanded ? 132
           : (pill.timerActive || pill.historyCount > 0) && pill.hasPlayer && !pill.expanded ? 264
           : restOnly ? 96
           : !present ? 232
           : pill.expanded ? 408 : bellOnly ? 72 : 232
    height: pill.notifying ? 76 + pill.replyExtra
            : pill.timerAlert ? 76
            : pill.homeOpen ? 64 + (pill.homeShowsNow ? 72 : 0) + (pill.homeTimersShown ? (pill.timerActive ? 72 : pill.homeSection === "" ? 44 : pill.customTimerOpen ? 114 : 84) : 0)
            : restOnly ? 22
            : !present ? 36
            : pill.expanded
              ? (bellOnly ? 20 + pill.listHeightShown + pill.replyExtra
                          : 165 + (pill.listHeightShown > 0 ? 12 + pill.listHeightShown : 0) + pill.replyExtra)
              : 36
    radius: pill.notifying ? Theme.radiusCard
            : pill.expanded || pill.homeOpen ? Theme.radiusIsland
            : pill.timerAlert ? Theme.radiusCard : height / 2
    color: Theme.surface
    border.width: 0
    clip: true

    // Entrada: nasce da borda de cima (escala 0,6 a 1 com fade). Saída: o mesmo caminho de
    // volta, mais curta. Com movimento reduzido, só o fade.
    transformOrigin: Item.Top
    opacity: present ? 1 : 0
    scale: present || motion.reduce ? 1 : 0.6
    visible: opacity > 0
    Behavior on opacity {
        NumberAnimation {
            duration: motion.duration(pill.present ? Theme.enterMs : Theme.exitMs)
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easeOut
        }
    }
    Behavior on scale {
        NumberAnimation {
            duration: motion.duration(pill.present ? Theme.enterMs : Theme.exitMs)
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easeOut
        }
    }


    // O morph: largura, altura e raio andam juntos, com mola leve (OutBack). Com "reduzir
    // movimento", um fade curto sem mola.
    Behavior on width  { MorphAnimation {} }
    Behavior on height { MorphAnimation {} }
    Behavior on radius { MorphAnimation {} }

    // Mouse dentro por 1 s: expande. Mouse dentro: não recolhe.
    // Mouse fora: espera 1 s e recolhe.
    HoverHandler {
        id: hover
        onHoveredChanged: pill.hoverChanged(hovered)
    }

    // Clique em qualquer lugar da pílula alterna entre compacta e expandida.
    // Os botões ficam por cima e capturam o clique antes.
    MouseArea {
        anchors.fill: parent
        // Com o mouse em cima, o timer não corre; ao sair, o HoverHandler cuida.
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: mouse => {
            if (mouse.button === Qt.LeftButton)
                pill.clicked()
            else if (pill.gesturesOn)
                pill.middleClicked()
        }
    }

    // Gestos: rolar muda o volume; arrastar 24 px para baixo expande.
    WheelHandler {
        enabled: pill.gesturesOn
        onWheel: event => pill.scrolled(event.angleDelta.y)
    }
    DragHandler {
        enabled: pill.gesturesOn && !pill.expanded
        target: null
        xAxis.enabled: false
        onActiveTranslationChanged: if (active && activeTranslation.y > 24) pill.draggedDown()
    }

    // As views ficam por cima do clique da pílula: os botões delas pegam o clique antes.
    Item {
        id: inner
        anchors.fill: parent
    }
}

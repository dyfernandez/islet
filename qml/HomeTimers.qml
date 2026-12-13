// SPDX-License-Identifier: GPL-3.0-or-later
//
// A parte de baixo do Início: os botões Timer e Foco (HomeActions) ou, com um dos dois
// rodando, a linha de contagem (HomeProgress). A contagem é do Countdown e do FocusSession.
import QtQuick

Item {
    id: view

    property bool shown: false
    // "Timer e foco" nas configurações: esconde os botões, nunca a linha de quem está contando.
    property bool actionsEnabled: true
    property bool customOpen: false          // o campo de "+ outro" está aberto (quem usa guarda isso)
    property string section: ""              // linha de opções aberta (idem)
    readonly property bool counting: countdown.active || focusSession.active
    signal sectionToggled(string section)
    signal timerChosen(int seconds)
    signal focusChosen(string preset)
    signal customRequested()
    signal customClosed()
    signal customStarted()

    function focusCustom() { actions.focusCustom() }

    height: counting ? 60 : section === "" ? 32 : customOpen ? 102 : 72
    visible: opacity > 0
    Reveal { target: view; shown: view.shown && (view.actionsEnabled || view.counting) }

    HomeActions {
        id: actions
        visible: !view.counting
        anchors.fill: parent
        section: view.section
        customOpen: view.customOpen
        onSectionToggled: s => view.sectionToggled(s)
        onTimerChosen: s => view.timerChosen(s)
        onFocusChosen: p => view.focusChosen(p)
        onCustomRequested: view.customRequested()
        onCustomClosed: view.customClosed()
        onCustomStarted: view.customStarted()
    }

    HomeProgress {
        visible: view.counting
        anchors.fill: parent
    }
}

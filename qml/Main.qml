// SPDX-License-Identifier: GPL-3.0-or-later
//
// A janela da ilha. Ela é transparente e fixa; só a "pílula" dentro dela muda
// de tamanho. (Redimensionar a janela a cada quadro seria pesado no Wayland.)

import QtQuick
import QtQuick.Window
import Islet

Window {
    id: root

    // Espaço máximo que a pílula pode ocupar (420 x 518), mais 40 px de folga em volta para a
    // sombra não ser cortada. A InputMask deixa o clique passar fora da pílula.
    width: 500
    height: 566
    color: "transparent"
    flags: Qt.FramelessWindowHint
    // O main.cpp configura o layer-shell e só então mostra a janela.
    visible: false

    // Só a área da pílula aceita cliques; o resto da janela deixa passar.
    InputMask {
        window: root
        // Escondida (ou sumindo), a pílula não pega mais cliques.
        rect: pill.present ? Qt.rect(pill.x, pill.y, pill.width, pill.height) : Qt.rect(0, 0, 0, 0)
        // A faixa da borda ativa, colada no topo da tela, também recebe o mouse.
        extraRect: edgeZone.visible ? Qt.rect(edgeZone.x, edgeZone.y, edgeZone.width, edgeZone.height) : Qt.rect(0, 0, 0, 0)
    }

    // ---- Quando a ilha abre, expande e recolhe -----------------------------
    // As regras (Início, expandir com o mouse, espiar a faixa nova, tempos) estão em
    // src/core/islandcoordinator.h; aqui só ligamos o que o mundo informa a ele.
    IslandCoordinator {
        id: island
        notifying: root.notifying
        timerAlert: root.timerAlert
        replyActive: reply.active
        onCustomTimerClosed: layerControl.setKeyboardFocus(false)
        onReplyCloseRequested: root.closeReply()
    }
    readonly property bool homeOpen: island.homeOpen
    readonly property bool expanded: island.expanded
    readonly property bool volumeMode: island.volumeMode
    readonly property bool historyOpen: island.historyOpen
    readonly property bool customTimerOpen: island.customTimerOpen

    // ---- Início ----------------------------------------------------------
    // Um painel que abre sem música nem aviso: hora, bateria do celular, engrenagem e,
    // com música, uma linha "tocando agora". Abre pela borda ativa (mouse no topo),
    // pela pílula de repouso ou por `islet --toggle`; ver Config (Home/Trigger).
    readonly property bool homeShowsNow: config.homeNowPlaying && mpris.hasPlayer
    property string clockTime: ""
    property string clockDate: ""

    // ---- Timer ----------------------------------------------------------
    // Quem está contando agora: o foco (azul) ou o timer (laranja). Nunca os dois.
    readonly property bool counting: countdown.active || focusSession.active
    readonly property var clock: focusSession.active ? focusSession : countdown
    readonly property color clockTone: focusSession.active ? Theme.blue : Theme.orange
    readonly property bool timerAlert: countdown.finished && !notifying
    function startTimer(seconds) {
        config.lastTimerSeconds = seconds
        countdown.startSeconds(seconds, "")
        island.closeCustomTimer()
        island.closeHome()
    }
    Connections {
        target: countdown
        function onFinishedNow() { island.timerFinished() }
    }

    function tickClock() {
        // `fixedClock` só existe no --snapshot (teste visual): o relógio parado deixa o quadro igual.
        const d = fixedClock !== "" ? new Date(fixedClock) : new Date()
        clockTime = Qt.formatTime(d, "hh:mm")
        clockDate = Qt.locale("pt_BR").toString(d, "ddd, d MMM")
    }

    Timer {
        interval: 1000
        repeat: true
        running: root.homeOpen
        triggeredOnStart: true
        onTriggered: root.tickClock()
    }
    Connections {
        target: settings
        function onHomeToggleRequested() { island.toggleHome() }
    }

    // A borda ativa: uma faixa invisível de 200 x 4 px no topo central da tela.
    Item {
        id: edgeZone
        visible: config.homeTrigger === "edge" || config.homeTrigger === "rest"
        x: (root.width - width) / 2
        y: 0
        width: 200
        height: 4
        HoverHandler {
            id: edgeHover
            onHoveredChanged: island.edgeHoverChanged(hovered)
        }
    }

    // Ângulo do disco (graus). Fica aqui, e não em cada capa, para a rotação
    // continuar de onde parou ao pausar e ao trocar de tamanho, sem saltos.
    property real discAngle: 0
    readonly property real discSecondsPerTurn: 10

    // Relógio único das animações contínuas (disco e barrinhas). Animar "a cada
    // quadro da tela" (60/s) deixava a ilha em ~7% de CPU tocando; a 25/s um
    // disco lento e umas barrinhas não perdem nada e gastam menos. O tempo usa o
    // relógio real, então a velocidade não muda se algum quadro atrasar.
    property real phase: 0   // segundos "dançando", só para as barrinhas
    Timer {
        interval: 40
        repeat: true
        running: mpris.playing && !motion.reduce   // movimento reduzido: disco e barras param
        property double last: 0
        onRunningChanged: last = Date.now()
        onTriggered: {
            const now = Date.now()
            const dt = (now - last) / 1000
            last = now
            root.discAngle = (root.discAngle + dt * 360 / root.discSecondsPerTurn) % 360
            root.phase += dt
        }
    }


    VolumeScroll { id: volumeScroll }
    CoverSampler { id: coverSampler }
    Timer { id: volumeFlash; interval: 1000 }   // a porcentagem fica 1 s na compacta

    Mpris {
        id: mpris
        onChanged: island.playerChanged(hasPlayer, title)
    }

    // ---- Notificações do desktop ----------------------------------------
    // Uma por vez; as que chegam enquanto outra aparece esperam na fila.
    // Qual aviso está na tela, por quanto tempo e quem espera a vez estão em
    // src/core/notificationflow.h; aqui só entram as condições (mouse em cima, resposta aberta).
    NotificationFlow {
        id: flow
        hovering: pill.hovered
        replying: reply.active
    }
    readonly property var currentNotif: flow.current    // { app, icon, title, body } ou null
    readonly property bool notifying: flow.notifying

    // Em modo demo, só vale o que a própria demo injeta (ver src/features/demo.h).
    function acceptsSource() { return !demoMode || demo.injecting }

    Notifications {
        id: desktopNotifications
        // O toque acabou (atendeu, recusou ou caiu): tira o cartão de chamada.
        onCallStopped: if (root.acceptsSource()) root.endCall()
        onReceived: (app, icon, title, body, silent, critical) => root.acceptsSource() &&
            root.pushNotif({ app: app, icon: icon, title: title, body: body, critical: critical }, silent)
    }

    // Recentes: aparecem num cartão embaixo do player expandido, pra não se perder
    // uma notificação que passou enquanto você olhava outra coisa. As regras (últimos 5,
    // 30 minutos, sem repetir o mesmo aviso) estão em src/core/history.h.
    History {
        id: history
        onChanged: island.historyCountChanged(count, mpris.hasPlayer)
    }

    Timer {
        interval: 60000
        repeat: true
        running: history.count > 0
        onTriggered: history.prune()
    }

    // ---- Responder (mensagens do celular via KDE Connect) -------------------
    // Quando a resposta abre, envia e fecha sozinha está em src/core/replysession.h; aqui
    // ficam só os efeitos sobre a ilha (parar de recolher, pedir o teclado).
    ReplySession {
        id: reply
        onOpened: {
            flow.stopTimer()
            island.replyOpened()
            layerControl.setKeyboardFocus(true)
        }
        onClosed: {
            layerControl.setKeyboardFocus(false)
            if (root.notifying)                    // volta a contar o tempo do aviso
                flow.rearm(1500)
            else
                island.replyClosed()
        }
        onFocusRequested: replyField.focusInput()
        onSendRequested: (device, id, text) => kdeconnect.sendReply(device, id, text)
    }
    // Campo de resposta (52) + a mensagem inteira em cima dele (altura variável, com folga).
    readonly property int replyExtra: reply.active ? replyField.previewHeight + 80 + replyField.quickExtra : 0

    KdeConnect {
        id: kdeconnect
        onPosted: (device, id, app, icon, title, text, canReply, silent, initial) => root.acceptsSource() &&
            root.pushNotif({ app: app, icon: icon, title: title, body: text,
                             reply: canReply ? { device: device, id: id } : null,
                             phoneId: device + "/" + id }, silent, initial)
        onRemoved: (device, id) => root.acceptsSource() && root.phoneRemoved(device + "/" + id)
        onCall: (device, event, number, name) => root.acceptsSource() && root.handleCall(event, number, name)
        onBattery: (device, charge, charging) => root.acceptsSource() && root.batteryChanged(charge, charging)
    }

    // `islet --demo`: avisos falsos pelos mesmos sinais das fontes (ver src/demo.h).
    Demo {
        id: demo
        notifications: desktopNotifications
        phone: kdeconnect
        timer: countdown
        onHomeRequested: island.openHome()
        onHomeCloseRequested: island.closeHome()
        onHomeSectionRequested: s => { if (island.homeSection !== s) island.toggleHomeSection(s) }
        onFocusDemoRequested: on => on ? focusSession.start("25+5") : focusSession.cancel()
        onPlayerRequested: if (mpris.hasPlayer && !root.notifying) island.setExpanded(true)
        onReplyRequested: if (root.currentNotif !== null && root.currentNotif.reply) root.openReply(root.currentNotif)
        onReplyDismissed: root.closeReply()
        onHistoryRequested: if (!root.notifying) island.openHistory()
        onHistoryReplyRequested: {
            const m = history.items.find(i => i.reply)
            if (m && !root.notifying) root.openReply(m)
        }
    }
    Component.onCompleted: {
        if (demoMode)
            demo.start()
        else if (config.takeWelcome())
            pushNotif({ app: "Islet", icon: "", title: "Islet está rodando",
                        body: "Passe o mouse no topo da tela para abrir o início." }, false)
    }

    // ---- Bateria do celular -------------------------------------------------
    // O nível e quando avisar "bateria baixa" estão em src/core/phonebattery.h.
    PhoneBattery { id: phoneBattery }

    function batteryChanged(charge, charging) {
        // Só avisa quando a queda acontece com a ilha rodando; ao ligar, só anota o nível.
        if (phoneBattery.update(charge, charging))
            pushNotif({ app: "Celular", icon: "", title: "Bateria baixa",
                        body: "O celular está com " + charge + "%", kind: "battery", level: charge }, false)
    }

    // ---- Chamadas da linha do celular ---------------------------------------
    // Tocando: o cartão fica na ilha até a chamada mudar de estado (a de agora passa à
    // frente de qualquer notificação, que espera na fila). Perdida: vira uma
    // notificação comum, que fica no histórico e no sino. Atender/recusar não dá: o
    // KDE Connect só avisa, não controla a chamada.
    function endCall() { flow.endCall() }

    // Entender o evento (tocando, perdida, terminou; nome ou número) está em src/core/calltracker.h.
    CallTracker { id: callTracker }

    function handleCall(event, number, name) {
        const call = callTracker.describe(event, number, name)
        if (call.kind === CallTracker.Ringing) {
            endCall()
            if (reply.active) closeReply()
            flow.showCall({ kind: "call", app: "Chamada recebida", icon: "", title: call.who, body: call.detail,
                            reply: null, phoneId: "", time: Date.now() })
        } else if (call.kind === CallTracker.Missed) {
            endCall()
            pushNotif({ app: "Chamada perdida", icon: "", title: call.who, body: call.detail, kind: "missed" }, false)
        } else {
            endCall()   // atendida ou encerrada: parou de tocar
        }
    }

    // O celular limpou a notificação (você leu lá, ou respondeu): some daqui também.
    function phoneRemoved(phoneId) {
        history.removeByPhoneId(phoneId)
        snoozeBox.removeByPhoneId(phoneId)
        flow.removeByPhoneId(phoneId, !reply.active)
    }

    // Clicar fora: o Plasma tira o foco da ilha e o campo de resposta fecha.
    onActiveChanged: reply.windowActiveChanged(active)

    function openReply(n) { reply.open(n, active) }
    function closeReply() { reply.close() }
    function sendReplyText(text) { reply.send(text) }

    // Mesma mensagem chegando por dois caminhos (celular e navegador) vira uma só.
    function sameText(a, b) { return a.title === b.title && a.body === b.body }

    // Adiados: voltam 1 h depois como um aviso novo (src/core/snoozebox.h).
    SnoozeBox {
        id: snoozeBox
        onDue: n => root.pushNotif(n, desktopNotifications.doNotDisturb(), false, true)
    }

    // Uma fase do foco virou: um cartão curto, que não vai para o histórico.
    Connections {
        target: focusSession
        function onPhaseChanged(notice) {
            flow.offer({ app: "Foco", kind: "focus", icon: "", title: notice, body: "", reply: null, phoneId: "", time: Date.now() })
        }
    }

    // Quando o aviso abre a ilha (Não Perturbe, VIP) está em src/core/notificationgate.h.
    NotificationGate { id: gate }

    // Quem não abre a ilha entra no histórico e no contador do sino mesmo assim.
    // initial: já estava na tela do celular quando a ilha subiu.
    // reminder: é um adiado voltando.
    function pushNotif(n, silent, initial, reminder) {
        // Apps e títulos que o usuário pediu para ignorar (~/.config/islet/islet.conf).
        if (config.isIgnored(n.app, n.title))
            return
        n.time = Date.now()
        if (n.reply === undefined) n.reply = null
        if (n.phoneId === undefined) n.phoneId = ""

        if (!reminder) snoozeBox.supersede(n)   // texto novo aposenta o adiado
        const outcome = reminder ? history.remind(n) : history.push(n)
        if (outcome === History.Merged) {
            // Já tinha chegado por outro caminho: se é o que está na tela, passa a valer esta cópia.
            if (currentNotif && sameText(currentNotif, n)) flow.replaceCurrent(n)
            return
        }
        if (outcome !== History.Added)
            return
        if (initial || reply.active || !gate.opensIsland(n.kind || "", silent, config.isVip(n.title, n.body), focusSession.silencing))
            return
        flow.offer(n)   // as que ficarem de fora continuam no histórico
    }

    PillShadow { target: pill }

    Pill {
        id: pill

        x: (root.width - width) / 2
        y: 8   // folga no topo; o pixel 0 da janela é da borda ativa
        notifying: root.notifying
        homeOpen: root.homeOpen
        timerAlert: root.timerAlert
        expanded: root.expanded
        timerActive: root.counting
        hasPlayer: mpris.hasPlayer
        historyCount: history.count
        homeTrigger: config.homeTrigger
        homeShowsNow: root.homeShowsNow
        homeTimersShown: config.homeTimers
        customTimerOpen: root.customTimerOpen
        homeSection: island.homeSection
        historyListHeight: playerView.historyHeight
        replyExtra: root.replyExtra
        gesturesOn: config.gestures && mpris.hasPlayer && !root.notifying && !root.homeOpen && !root.timerAlert
                    && !root.historyOpen && !reply.active
        onScrolled: delta => {
            if (mpris.volume < 0)
                return
            mpris.setVolume(volumeScroll.apply(mpris.volume, delta))
            volumeFlash.restart()
        }
        onMiddleClicked: mpris.playPause()
        onDraggedDown: island.setExpanded(true)
        onHoverChanged: hovered => island.pillHoverChanged(hovered, restOnly)
        onClicked: island.pillClicked(restOnly)

        // ---- Só o sino (sem player, com notificações guardadas) ----------
        Row {
            visible: pill.bellOnly && !root.expanded && !root.notifying && !root.homeOpen && !root.counting && !root.timerAlert
            anchors.centerIn: parent
            spacing: 6
            Icon { name: "bell"; filled: true; size: 16; color: Theme.red; anchors.verticalCenter: parent.verticalCenter }
            Text {
                text: history.count
                color: "white"
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        // ---- Contorno na cor da capa (o anel do timer e do foco têm prioridade) ------
        Rectangle {
            anchors.fill: parent
            z: 9
            radius: pill.radius
            color: "transparent"
            border.width: 2
            border.color: coverSampler.hasColor ? coverSampler.color : "transparent"
            visible: config.coverOutline && playerView.shown && coverSampler.hasColor && !root.counting
        }

        // ---- Anel do timer ------------------------------------------------
        // Contorno laranja que se esgota; ao terminar, fica inteiro. Pausado, esmaece.
        Ring {
            anchors.fill: parent
            z: 10
            visible: root.counting || root.timerAlert
            progress: countdown.finished ? 1 : root.clock.durationMs > 0 ? root.clock.remainingMs / root.clock.durationMs : 0
            color: root.clockTone
            opacity: root.clock.paused ? 0.45 : 1
            cornerRadius: pill.radius
            lineWidth: 2
        }

        // ---- Timer sozinho (sem música): ícone e tempo --------------------
        TimerView {
            anchors.fill: parent
            shown: pill.timerOnly && !root.expanded
            timer: root.clock
            tone: root.clockTone
            focusing: focusSession.active
        }

        // ---- Timer terminou ------------------------------------------------
        TimerAlert {
            anchors.fill: parent
            shown: root.timerAlert
            timer: countdown
        }

        // ---- Início: atalhos do timer ou o timer em andamento ------------
        HomeTimers {
            id: homeTimers
            x: 16
            y: 60 + (root.homeShowsNow ? 72 : 0)
            width: parent.width - 32
            shown: root.homeOpen && !root.notifying && !root.timerAlert
            actionsEnabled: config.homeTimers
            customOpen: root.customTimerOpen
            section: island.homeSection
            onSectionToggled: s => { island.toggleHomeSection(s); layerControl.setKeyboardFocus(false) }
            onFocusChosen: preset => {
                if (focusSession.start(preset))
                    config.lastFocusPreset = preset
                island.closeHome()
            }
            onTimerChosen: seconds => root.startTimer(seconds)
            onCustomRequested: { island.openCustomTimer(); layerControl.setKeyboardFocus(true); focusCustom() }
            onCustomClosed: island.closeCustomTimer()
            onCustomStarted: { island.closeCustomTimer(); island.closeHome() }
        }

        // ---- Início ------------------------------------------------------
        HomePane {
            anchors.fill: parent
            shown: root.homeOpen && !root.notifying && !root.timerAlert
            clock: root.clockTime
            date: root.clockDate
            showsNow: root.homeShowsNow
            player: mpris
            battery: phoneBattery
            discAngle: root.discAngle
            onNowPlayingClicked: { island.closeHome(); island.setExpanded(true) }
        }

        // ---- Visual compacto -------------------------------------------
        PlayerCompact {
            anchors.fill: parent
            shown: !(root.expanded || root.notifying || root.homeOpen || root.timerAlert || !mpris.hasPlayer)
            player: mpris
            timer: root.clock
            tone: root.clockTone
            focusing: focusSession.active
            volumeText: volumeFlash.running ? Math.round(mpris.volume * 100) + "%" : ""
            notifCount: history.count
            discAngle: root.discAngle
            phase: root.phase
            marqueeActive: !root.expanded
        }

        // ---- Visual de notificação --------------------------------------
        NotificationView {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            shown: root.notifying
            notification: root.currentNotif
            replyActive: reply.active
            // Mensagem que aceita resposta: clicar abre o campo; só o ✕ dispensa.
            // As outras notificações continuam sumindo com um clique.
            onActivated: {
                if (root.currentNotif && root.currentNotif.reply !== null) {
                    if (!reply.active)
                        root.openReply(root.currentNotif)
                } else {
                    flow.dismiss()
                }
            }
            onReplyRequested: root.openReply(root.currentNotif)
            onSnoozeRequested: {
                if (snoozeBox.add(root.currentNotif)) {
                    history.remove(root.currentNotif)
                    flow.dismiss()
                }
            }
            onDismissRequested: {
                if (reply.active)
                    root.closeReply()
                flow.dismiss()
            }
        }

        // ---- Visual expandido ------------------------------------------
        PlayerExpanded {
            id: playerView
            anchors.fill: parent
            shown: root.expanded && !root.notifying && !root.homeOpen && !root.timerAlert
            expanded: root.expanded
            player: mpris
            discAngle: root.discAngle
            volumeMode: root.volumeMode
            onVolumeModeToggled: island.toggleVolumeMode()
            onCoverSampled: image => coverSampler.sample(image)
            onCoverGone: coverSampler.clear()
            recent: history
            historyOpen: root.historyOpen
            replyActive: reply.active
            onHistoryOpenRequested: island.openHistory()
            onReplyRequested: n => root.openReply(n)
        }

        // ---- Resposta: a mensagem inteira em cima e a barra de texto na base -------------
        ReplyField {
            id: replyField
            anchors.fill: parent
            session: reply
            quickReplies: config.quickReplies
            onSendRequested: text => root.sendReplyText(text)
            onEscaped: {
                // Esc fecha o campo e já recolhe a ilha (sem esperar os temporizadores).
                root.closeReply()
                flow.dismiss()
                island.setExpanded(false)
            }
        }
    }
}

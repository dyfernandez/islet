// SPDX-License-Identifier: GPL-3.0-or-later
//
// A janela da ilha. Ela é transparente e fixa; só a "pílula" dentro dela muda
// de tamanho. (Redimensionar a janela a cada quadro seria pesado no Wayland.)

import QtQuick
import QtQuick.Window
import Islet

Window {
    id: root

    // Espaço máximo que a pílula pode ocupar.
    width: 480
    height: 526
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

    // ---- Início ----------------------------------------------------------
    // Um painel que abre sem música nem aviso: hora, bateria do celular, engrenagem e,
    // com música, uma linha "tocando agora". Abre pela borda ativa (mouse no topo),
    // pela pílula de repouso ou por `islet --toggle`; ver Config (Home/Trigger).
    property bool homeOpen: false
    readonly property bool homeShowsNow: config.homeNowPlaying && mpris.hasPlayer
    property string clockTime: ""
    property string clockDate: ""

    // ---- Timer ----------------------------------------------------------
    readonly property bool timerAlert: countdown.finished && !notifying
    property bool customTimerOpen: false
    property bool timerCompact: false
    function fmtRemaining(ms) {
        const total = Math.ceil(ms / 1000)
        const h = Math.floor(total / 3600)
        const m = Math.floor((total % 3600) / 60)
        const sec = total % 60
        const two = n => (n < 10 ? "0" : "") + n
        return h > 0 ? h + ":" + two(m) + ":" + two(sec) : m + ":" + two(sec)
    }
    // 300000 -> "5 min"; 90000 -> "1 min 30 s"; 5400000 -> "1 h 30 min"
    function fmtDuration(ms) {
        const total = Math.round(ms / 1000)
        const h = Math.floor(total / 3600), m = Math.floor((total % 3600) / 60), sec = total % 60
        const parts = []
        if (h) parts.push(h + " h")
        if (m) parts.push(m + " min")
        if (sec) parts.push(sec + " s")
        return parts.join(" ")
    }
    function closeCustomTimer() {
        customTimerOpen = false
        layerControl.setKeyboardFocus(false)
    }
    function startTimer(seconds) {
        countdown.startSeconds(seconds, "")
        closeCustomTimer()
        closeHome()
    }
    Connections {
        target: countdown
        function onFinishedNow() { root.closeHome(); root.closeCustomTimer(); root.expanded = false }
    }

    function tickClock() {
        const d = new Date()
        clockTime = Qt.formatTime(d, "hh:mm")
        clockDate = Qt.locale("pt_BR").toString(d, "ddd, d MMM")
    }
    function openHome() {
        if (notifying || timerAlert) return
        expanded = false
        homeOpen = true
        // Aberto por comando com o mouse longe: fecha sozinho em 5 s. Com o mouse em cima,
        // o temporizador se renova até ele sair.
        homeCloseTimer.interval = 5000
        homeCloseTimer.restart()
    }
    function closeHome() { homeOpen = false; homeCloseTimer.stop(); if (customTimerOpen) closeCustomTimer() }
    function toggleHome() { if (homeOpen) closeHome(); else openHome() }
    onNotifyingChanged: if (notifying) closeHome()

    Timer {
        interval: 1000
        repeat: true
        running: root.homeOpen
        triggeredOnStart: true
        onTriggered: root.tickClock()
    }
    Timer {
        id: homeCloseTimer
        onTriggered: if (hover.hovered || edgeHover.hovered || root.customTimerOpen) restart(); else root.closeHome()
    }
    Timer {
        id: edgeTimer
        interval: 250   // mouse parado na borda; só passar por ali não abre
        onTriggered: root.openHome()
    }
    Connections {
        target: settings
        function onHomeToggleRequested() { root.toggleHome() }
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
            onHoveredChanged: {
                if (hovered) {
                    edgeTimer.restart()
                    homeCloseTimer.stop()
                } else {
                    edgeTimer.stop()
                    if (root.homeOpen) { homeCloseTimer.interval = 1000; homeCloseTimer.restart() }
                }
            }
        }
    }

    // Duração de uma animação, respeitando a velocidade do Plasma (0 = instantâneo) e o
    // movimento reduzido (só um fade curto).
    function dur(ms) {
        if (motion.scale <= 0) return 0
        return motion.reduce ? 120 : Math.round(ms * motion.scale)
    }

    property bool expanded: false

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

    // Quando verdadeiro, a barra de volume ocupa o lugar dos botões.
    property bool volumeMode: false
    onExpandedChanged: if (!expanded) { volumeMode = false; historyOpen = false; if (!notifying && replyTarget !== null) closeReply() }
    property string lastTitle: ""

    Mpris {
        id: mpris
        onChanged: {
            if (!hasPlayer) {
                root.expanded = false
                root.lastTitle = ""   // quando algo voltar a tocar, a ilha "espia" de novo
            } else if (title !== root.lastTitle) {
                // Faixa nova: abre um instante para mostrar o que começou.
                root.lastTitle = title
                // Espiar é o evento de menor prioridade: não abre por cima de um aviso,
                // de uma chamada ou de uma resposta em andamento.
                if (!root.notifying && !root.homeOpen && !root.timerAlert && root.replyTarget === null) {
                    root.expanded = true
                    collapseTimer.interval = 4000   // espiar: fica 4 s se ninguém mexer
                    collapseTimer.restart()
                }
            }
        }
    }

    // ---- Notificações do desktop ----------------------------------------
    // Uma por vez; as que chegam enquanto outra aparece esperam na fila.
    property var currentNotif: null          // { app, icon, title, body } ou null
    readonly property bool notifying: currentNotif !== null
    property var notifQueue: []
    readonly property int maxQueued: 5

    // ---- Prioridade --------------------------------------------------------
    // Quem espera na fila passa na frente por nível; dentro do mesmo nível vale a ordem
    // de chegada. Ninguém interrompe o que já está na tela (só a chamada, que fura).
    //   5 chamada tocando  >  4 mensagem que dá pra responder e chamada perdida
    //   >  3 bateria baixa e aviso crítico  >  2 notificação comum
    // (e, abaixo de tudo, o "espiar" da música, que nem entra na fila.)
    function priorityOf(n) {
        if (n.kind === "call") return 5
        if (n.reply !== null && n.reply !== undefined) return 4
        if (n.kind === "missed") return 4
        if (n.kind === "battery" || n.critical === true) return 3
        return 2
    }

    function enqueue(n) {
        const p = priorityOf(n)
        const q = notifQueue.slice()
        let at = q.findIndex(x => priorityOf(x) < p)
        if (at < 0) at = q.length
        q.splice(at, 0, n)
        if (q.length > maxQueued)
            q.pop()   // fila cheia: sai a de menor prioridade (e, entre iguais, a mais nova)
        notifQueue = q
    }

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
    // uma notificação que passou enquanto você olhava outra coisa.
    property var notifHistory: []            // a mais nova primeiro
    readonly property int maxHistory: 5
    readonly property int historyMinutes: 30

    function pruneHistory() {
        const limit = Date.now() - historyMinutes * 60 * 1000
        notifHistory = notifHistory.filter(n => n.time > limit)
    }

    // Lista aberta: mostra todas as recentes (até maxHistory) em vez de só a mais nova.
    property bool historyOpen: false
    readonly property int visibleHistoryRows: historyOpen ? notifHistory.length : Math.min(1, notifHistory.length)
    onNotifHistoryChanged: {
        if (notifHistory.length <= 1) historyOpen = false
        if (notifHistory.length === 0 && !mpris.hasPlayer && replyTarget === null) expanded = false
    }

    function removeHistoryAt(index) {
        notifHistory = notifHistory.filter((_, i) => i !== index)
    }

    Timer {
        interval: 60000
        repeat: true
        running: root.notifHistory.length > 0
        onTriggered: root.pruneHistory()
    }

    // ---- Responder (mensagens do celular via KDE Connect) -------------------
    property var replyTarget: null           // a notificação que está sendo respondida
    property bool replySent: false           // mostra "Enviado" um instante
    // Campo de resposta (52) + a mensagem inteira em cima dele (altura variável, com folga).
    readonly property int replyExtra: replyTarget !== null ? 52 + replyPreview.height + 10 : 0

    KdeConnect {
        id: kdeconnect
        onPosted: (device, id, app, icon, title, text, canReply, silent) => root.acceptsSource() &&
            root.pushNotif({ app: app, icon: icon, title: title, body: text,
                             reply: canReply ? { device: device, id: id } : null,
                             phoneId: device + "/" + id }, silent)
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
        onHomeRequested: root.openHome()
        onPlayerRequested: if (mpris.hasPlayer && !root.notifying) root.expanded = true
    }
    Component.onCompleted: if (demoMode) demo.start()

    // ---- Bateria do celular -------------------------------------------------
    property int phoneCharge: -1             // -1 = ainda não sei
    property bool phoneCharging: false
    property int lowBatteryStep: 0           // 0 nada avisado, 1 avisou 20%, 2 avisou 10%

    function batteryChanged(charge, charging) {
        const known = phoneCharge >= 0
        phoneCharge = charge
        phoneCharging = charging
        if (charging || charge > 30) {       // recarregou: rearma os avisos
            lowBatteryStep = 0
            return
        }
        const step = charge <= 10 ? 2 : charge <= 20 ? 1 : 0
        if (step > lowBatteryStep) {
            lowBatteryStep = step
            // Só avisa quando a queda acontece com a ilha rodando; ao ligar, só anota o nível.
            if (known)
                pushNotif({ app: "Celular", icon: "", title: "Bateria baixa",
                            body: "O celular está com " + charge + "%", kind: "battery" }, false)
        }
    }

    // ---- Chamadas da linha do celular ---------------------------------------
    // Tocando: o cartão fica na ilha até a chamada mudar de estado (a de agora passa à
    // frente de qualquer notificação, que espera na fila). Perdida: vira uma
    // notificação comum, que fica no histórico e no sino. Atender/recusar não dá: o
    // KDE Connect só avisa, não controla a chamada.
    readonly property int callRingingMs: 45000   // rede de segurança se o aviso de fim não vier

    function endCall() {
        if (currentNotif !== null && currentNotif.kind === "call")
            dismissNotif()
    }

    function handleCall(event, number, name) {
        // O celular manda "unknown number" quando o número vem oculto; e, sem contato, o
        // nome vem igual ao número. Mostra cada informação uma vez só.
        const unknown = t => t === "" || t.toLowerCase() === "unknown number"
        const who = !unknown(name) ? name : !unknown(number) ? number : "Número desconhecido"
        const detail = (!unknown(name) && !unknown(number) && name !== number) ? number : ""
        if (event === "callReceived") {
            endCall()
            if (replyTarget !== null) closeReply()
            // a notificação que estava aparecendo volta pro começo da fila
            if (currentNotif !== null) enqueue(currentNotif)
            currentNotif = { kind: "call", app: "Chamada recebida", icon: "", title: who, body: detail,
                             reply: null, phoneId: "", time: Date.now() }
            notifTimer.interval = callRingingMs
            notifTimer.restart()
        } else if (event === "missedCall") {
            endCall()
            pushNotif({ app: "Chamada perdida", icon: "", title: who, body: detail, kind: "missed" }, false)
        } else {
            endCall()   // atendida ou encerrada: parou de tocar
        }
    }

    // O celular limpou a notificação (você leu lá, ou respondeu): some daqui também.
    function phoneRemoved(phoneId) {
        notifHistory = notifHistory.filter(h => h.phoneId !== phoneId)
        notifQueue = notifQueue.filter(q => q.phoneId !== phoneId)
        if (currentNotif && currentNotif.phoneId === phoneId && replyTarget === null)
            dismissNotif()
    }

    // Clicar fora: o Plasma tira o foco da ilha e o campo de resposta fecha, devolvendo o
    // teclado ao outro programa. (Só vale depois de a ilha ter ganhado o foco uma vez.)
    property bool replyHadFocus: false
    onActiveChanged: {
        if (active) {
            if (replyTarget !== null) replyHadFocus = true
        } else if (replyTarget !== null && replyHadFocus) {
            closeReply()
        }
    }

    function openReply(n) {
        replySent = false
        replyHadFocus = active
        replyTarget = n
        notifTimer.stop()
        collapseTimer.stop()
        layerControl.setKeyboardFocus(true)
        replyFocusTimer.restart()
    }

    function closeReply() {
        replyTarget = null
        replySent = false
        layerControl.setKeyboardFocus(false)
        replyIdleTimer.stop()
        if (notifying) {                       // volta a contar o tempo do aviso
            notifTimer.interval = 1500
            notifTimer.restart()
        } else if (expanded && !hover.hovered) {
            collapseTimer.interval = 1000
            collapseTimer.restart()
        }
    }

    function sendReplyText(text) {
        const t = text.trim()
        if (t === "" || replyTarget === null || replyTarget.reply === null)
            return
        replyIdleTimer.stop()
        kdeconnect.sendReply(replyTarget.reply.device, replyTarget.reply.id, t)
        replySent = true
        replySentTimer.restart()
    }

    Timer {                                  // dá tempo da ilha aparecer antes de pedir o foco
        id: replyFocusTimer
        interval: 120
        onTriggered: { replyInput.forceActiveFocus(); replyIdleTimer.restart() }
    }
    Timer {                                  // esqueceu o campo aberto: solta o teclado
        id: replyIdleTimer
        interval: 60000
        onTriggered: root.closeReply()
    }
    Timer {
        id: replySentTimer
        interval: 1100
        onTriggered: root.closeReply()
    }

    // Mesma mensagem chegando por dois caminhos (celular e navegador) vira uma só.
    function sameText(a, b) { return a.title === b.title && a.body === b.body }

    // silent (Não Perturbe): entra no histórico e no contador do sino, sem abrir a ilha.
    function pushNotif(n, silent) {
        // Apps e títulos que o usuário pediu para ignorar (~/.config/islet/islet.conf).
        if (config.isIgnored(n.app, n.title))
            return
        n.time = Date.now()
        if (n.reply === undefined) n.reply = null
        if (n.phoneId === undefined) n.phoneId = ""
        const fresh = h => n.time - h.time < 8000

        if (n.phoneId !== "") {
            // A mesma notificação do celular, atualizada (chegou mensagem nova nela).
            const same = notifHistory.find(h => h.phoneId === n.phoneId)
            if (same && sameText(same, n)) {
                // nada novo: só garante que a resposta continua valendo
                notifHistory = notifHistory.map(h => h.phoneId === n.phoneId ? Object.assign({}, h, { reply: n.reply }) : h)
                return
            }
            // Já chegou antes por outro caminho (ex.: navegador)? Junta, sem abrir de novo.
            const twin = notifHistory.find(h => h.phoneId === "" && sameText(h, n) && fresh(h))
            if (twin) {
                notifHistory = [n].concat(notifHistory.filter(h => h !== twin))
                if (currentNotif && sameText(currentNotif, n)) currentNotif = n
                return
            }
            notifHistory = notifHistory.filter(h => h.phoneId !== n.phoneId)
        } else if (notifHistory.some(h => sameText(h, n) && fresh(h))) {
            return   // duplicata de algo que acabou de chegar
        }

        notifHistory = [n].concat(notifHistory).slice(0, maxHistory)
        pruneHistory()
        if (silent || replyTarget !== null)
            return
        if (!notifying) {
            showNotif(n)
        } else {
            enqueue(n)   // as que ficarem de fora continuam no histórico
        }
    }

    function showNotif(n) {
        currentNotif = n
        // 5 s, mais um pouco se o texto for longo (até +4 s).
        const extra = Math.min(4000, Math.max(0, (n.title + n.body).length - 60) * 40)
        notifTimer.interval = 5000 + extra
        notifTimer.restart()
    }

    function dismissNotif() {
        notifTimer.stop()
        currentNotif = null
        if (notifQueue.length > 0)
            nextNotifTimer.restart()   // pequena pausa: a pílula encolhe e já abre a próxima
    }

    Timer {
        id: notifTimer
        // Com o mouse em cima, continua lendo: só passa quando o mouse sai.
        onTriggered: if ((hover.hovered && !(root.currentNotif && root.currentNotif.kind === "call")) || root.replyTarget !== null) restart(); else root.dismissNotif()
    }

    Timer {
        id: nextNotifTimer
        interval: 450
        onTriggered: {
            const next = root.notifQueue[0]
            root.notifQueue = root.notifQueue.slice(1)
            root.showNotif(next)
        }
    }

    // Recolhe a pílula. O intervalo muda conforme o motivo (veja o uso abaixo).
    Timer {
        id: collapseTimer
        interval: 1000
        onTriggered: if (!hover.hovered && root.replyTarget === null) root.expanded = false
    }

    // 83 -> "1:23"
    function formatTime(totalSeconds) {
        const m = Math.floor(totalSeconds / 60)
        const sec = totalSeconds % 60
        return m + ":" + (sec < 10 ? "0" : "") + sec
    }

    Rectangle {
        id: pill

        x: (root.width - width) / 2
        y: 6   // folga no topo; o pixel 0 da janela é da borda ativa
        // Sem player, a ilha só aparece se houver notificação guardada: um sino com o
        // contador (e, aberta, só a lista).
        readonly property bool bellOnly: !mpris.hasPlayer && root.notifHistory.length > 0
        // Presente = tem algo a mostrar. Ausente, a pílula mantém o tamanho compacto e some
        // por fade e escala (não encolhe até zero).
        // Pílula de repouso (opção A): uma cápsula pequena, só quando não há mais nada a mostrar.
        readonly property bool restOnly: config.homeTrigger === "rest" && !root.notifying && !root.homeOpen
                                         && !mpris.hasPlayer && !bellOnly && !countdown.active && !root.timerAlert
        readonly property bool timerOnly: countdown.active && !mpris.hasPlayer && !root.notifying && !root.homeOpen
        readonly property bool present: root.notifying || root.homeOpen || root.timerAlert || countdown.active
                                        || mpris.hasPlayer || bellOnly || restOnly
        width: root.notifying || root.homeOpen || root.timerAlert ? 420
               : timerOnly && !root.expanded ? 132
               : countdown.active && mpris.hasPlayer && !root.expanded ? 264
               : restOnly ? 96
               : !present ? 230
               : root.expanded ? 420 : bellOnly ? 78 : 230
        height: root.notifying ? 92 + root.replyExtra
                : root.timerAlert ? 84
                : root.homeOpen ? 56 + (root.homeShowsNow ? 60 : 0) + (config.homeTimers ? 40 : 0)
                : restOnly ? 22
                : !present ? 38
                : root.expanded
                  ? (bellOnly ? 20 + root.visibleHistoryRows * 34 - 4 + root.replyExtra
                              : 128 + (root.visibleHistoryRows > 0 ? 8 + root.visibleHistoryRows * 34 : 0) + root.replyExtra)
                  : 38
        radius: root.notifying || root.expanded || root.homeOpen || root.timerAlert ? 30 : height / 2
        color: Theme.surface
        border.width: 1
        border.color: Theme.hairline
        clip: true

        // Entrada: nasce da borda de cima (escala 0,6 a 1 com fade). Saída: o mesmo caminho de
        // volta, mais curta. Com movimento reduzido, só o fade.
        transformOrigin: Item.Top
        opacity: present ? 1 : 0
        scale: present || motion.reduce ? 1 : 0.6
        visible: opacity > 0
        Behavior on opacity {
            NumberAnimation {
                duration: root.dur(pill.present ? Theme.enterMs : Theme.exitMs)
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easeOut
            }
        }
        Behavior on scale {
            NumberAnimation {
                duration: root.dur(pill.present ? Theme.enterMs : Theme.exitMs)
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easeOut
            }
        }

        Behavior on width  { NumberAnimation { duration: root.dur(Theme.morphMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }
        Behavior on height { NumberAnimation { duration: root.dur(Theme.morphMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }
        Behavior on radius { NumberAnimation { duration: root.dur(Theme.morphMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

        // Mouse dentro por 1 s: expande. Mouse dentro: não recolhe.
        // Mouse fora: espera 1 s e recolhe.
        HoverHandler {
            id: hover
            onHoveredChanged: {
                // Início aberto: o mouse em cima o mantém aberto; ao sair, fecha em 1 s.
                if (root.homeOpen) {
                    if (hovered) homeCloseTimer.stop()
                    else { homeCloseTimer.interval = 1000; homeCloseTimer.restart() }
                    return
                }
                // Pílula de repouso: o mouse em cima abre o início.
                if (pill.restOnly) {
                    if (hovered) edgeTimer.restart(); else edgeTimer.stop()
                    return
                }
                if (hovered) {
                    collapseTimer.stop()
                    if (!root.expanded)
                        expandTimer.restart()
                } else {
                    expandTimer.stop()   // passou o mouse rápido: não expande
                    if (root.expanded) {
                        collapseTimer.interval = 1000
                        collapseTimer.restart()
                    }
                }
            }
        }

        Timer {
            id: expandTimer
            interval: 1000
            onTriggered: if (hover.hovered && !root.timerAlert) root.expanded = true
        }

        // Clique em qualquer lugar da pílula alterna entre compacta e expandida.
        // Os botões ficam por cima e capturam o clique antes.
        MouseArea {
            anchors.fill: parent
            // Com o mouse em cima, o timer não corre; ao sair, o HoverHandler cuida.
            onClicked: {
                if (pill.restOnly) root.openHome()
                else if (!root.homeOpen && !root.timerAlert) root.expanded = !root.expanded
            }
        }

        // ---- Só o sino (sem player, com notificações guardadas) ----------
        Rectangle {
            visible: pill.bellOnly && !root.expanded && !root.notifying && !root.homeOpen && !countdown.active && !root.timerAlert
            anchors.centerIn: parent
            height: 22
            width: soloRow.implicitWidth + 16
            radius: 11
            color: Theme.red
            Row {
                id: soloRow
                anchors.centerIn: parent
                spacing: 3
                Icon { name: "bell-fill"; size: 13; anchors.verticalCenter: parent.verticalCenter }
                Text {
                    text: root.notifHistory.length
                    color: "white"
                    font.pixelSize: 13
                    font.bold: true
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        // ---- Anel do timer ------------------------------------------------
        // Contorno laranja que se esgota; ao terminar, fica inteiro. Pausado, esmaece.
        Ring {
            anchors.fill: parent
            z: 10
            visible: countdown.active || root.timerAlert
            progress: countdown.finished ? 1 : countdown.durationMs > 0 ? countdown.remainingMs / countdown.durationMs : 0
            color: Theme.orange
            opacity: countdown.paused ? 0.45 : 1
            cornerRadius: pill.radius
            lineWidth: 2.5
        }

        // ---- Timer sozinho (sem música): ícone e tempo --------------------
        Item {
            anchors.fill: parent
            opacity: pill.timerOnly && !root.expanded ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }
            Row {
                anchors.centerIn: parent
                spacing: 7
                Icon {
                    name: "timer-fill"
                    size: 16
                    tint: countdown.paused ? Theme.textSecondary : Theme.orange
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: root.fmtRemaining(countdown.remainingMs)
                    color: countdown.paused ? Theme.textSecondary : Theme.orange
                    font.pixelSize: 15
                    font.weight: Font.DemiBold
                    font.features: { "tnum": 1 }
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        // ---- Timer terminou ------------------------------------------------
        Item {
            anchors.fill: parent
            opacity: root.timerAlert ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            Icon {
                id: alertIcon
                name: "timer-fill"
                size: 28
                tint: Theme.orange
                x: 22
                anchors.verticalCenter: parent.verticalCenter
            }
            Column {
                anchors.left: alertIcon.right
                anchors.leftMargin: 14
                anchors.right: alertButtons.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    text: "Acabou"
                    color: Theme.text
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                Text {
                    width: parent.width
                    text: countdown.label !== "" ? countdown.label : "Timer de " + root.fmtDuration(countdown.durationMs)
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
            }
            Row {
                id: alertButtons
                anchors.right: parent.right
                anchors.rightMargin: 18
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8
                Rectangle {
                    width: snoozeLabel.implicitWidth + 24
                    height: 34
                    radius: 17
                    color: snoozeArea.pressed ? "#40EBEBF5" : Theme.fill
                    Text { id: snoozeLabel; anchors.centerIn: parent; text: "+5 min"; color: Theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
                    MouseArea { id: snoozeArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.snooze(300) }
                }
                Rectangle {
                    width: stopLabel.implicitWidth + 24
                    height: 34
                    radius: 17
                    color: stopArea.pressed ? "#CCFF9F0A" : Theme.orange
                    Text { id: stopLabel; anchors.centerIn: parent; text: "Parar"; color: "black"; font.pixelSize: 13; font.weight: Font.DemiBold }
                    MouseArea { id: stopArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.dismiss() }
                }
            }
        }

        // ---- Início: atalhos do timer ou o timer em andamento ------------
        Item {
            id: homeTimers
            x: 16
            y: 52 + (root.homeShowsNow ? 60 : 0)
            width: parent.width - 32
            height: 32
            opacity: root.homeOpen && !root.notifying && !root.timerAlert && config.homeTimers ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            // Sem timer: 5, 10, 25 e "+ outro".
            Row {
                visible: !countdown.active && !root.customTimerOpen
                spacing: 8
                anchors.verticalCenter: parent.verticalCenter
                Repeater {
                    model: [{t: "5 min", s: 300}, {t: "10 min", s: 600}, {t: "25 min", s: 1500}]
                    Rectangle {
                        required property var modelData
                        width: chipText.implicitWidth + 26
                        height: 32
                        radius: 16
                        color: chipArea.pressed ? "#40EBEBF5" : chipArea.containsMouse ? "#33EBEBF5" : Theme.fill
                        Text { id: chipText; anchors.centerIn: parent; text: modelData.t; color: Theme.text; font.pixelSize: 13 }
                        MouseArea { id: chipArea; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: root.startTimer(modelData.s) }
                    }
                }
                Rectangle {
                    width: otherText.implicitWidth + 26
                    height: 32
                    radius: 16
                    color: otherArea.containsMouse ? "#33EBEBF5" : Theme.fill
                    Text { id: otherText; anchors.centerIn: parent; text: "+ outro"; color: Theme.textSecondary; font.pixelSize: 13 }
                    MouseArea {
                        id: otherArea
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: { root.customTimerOpen = true; layerControl.setKeyboardFocus(true); customField.forceActiveFocus() }
                    }
                }
            }

            // "+ outro": digita a duração (7, 7m, 90s, 1h30, 25:00).
            Rectangle {
                visible: root.customTimerOpen && !countdown.active
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 32
                radius: 16
                color: Theme.fill
                border.width: 1
                border.color: customField.activeFocus ? Theme.blue : Theme.hairline
                TextInput {
                    id: customField
                    anchors.left: parent.left
                    anchors.right: startHint.left
                    anchors.leftMargin: 14
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    color: Theme.text
                    font.pixelSize: 14
                    clip: true
                    onVisibleChanged: if (visible) { text = ""; forceActiveFocus() }
                    onAccepted: { if (countdown.start(text, "")) { root.closeCustomTimer(); root.closeHome() } }
                    Keys.onEscapePressed: root.closeCustomTimer()
                    Text {
                        visible: customField.text === ""
                        text: "Ex.: 7, 90s, 1h30, 25:00"
                        color: Theme.textSecondary
                        font.pixelSize: 14
                    }
                }
                Text {
                    id: startHint
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Enter"
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
            }

            // Timer em andamento: tempo, pausar e cancelar.
            Item {
                visible: countdown.active
                anchors.fill: parent
                Icon {
                    id: runIcon
                    name: "timer-fill"
                    size: 18
                    tint: countdown.paused ? Theme.textSecondary : Theme.orange
                    anchors.verticalCenter: parent.verticalCenter
                    x: 4
                }
                Text {
                    anchors.left: runIcon.right
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.fmtRemaining(countdown.remainingMs)
                    color: countdown.paused ? Theme.textSecondary : Theme.orange
                    font.pixelSize: 20
                    font.weight: Font.DemiBold
                    font.features: { "tnum": 1 }
                }
                Text {
                    anchors.right: runButtons.left
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: "toca às " + countdown.endsAtText
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    visible: !countdown.paused
                }
                Row {
                    id: runButtons
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Rectangle {
                        width: 32; height: 32; radius: 16
                        color: pauseArea.pressed ? "#40EBEBF5" : Theme.fill
                        Icon { anchors.centerIn: parent; name: countdown.paused ? "play-fill" : "pause-fill"; size: 16 }
                        MouseArea { id: pauseArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.paused ? countdown.resume() : countdown.pause() }
                    }
                    Rectangle {
                        width: 32; height: 32; radius: 16
                        color: cancelArea.pressed ? "#40EBEBF5" : Theme.fill
                        Icon { anchors.centerIn: parent; name: "x-bold"; size: 14 }
                        MouseArea { id: cancelArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: countdown.cancel() }
                    }
                }
            }
        }

        // ---- Início ------------------------------------------------------
        Item {
            id: homePane
            anchors.fill: parent
            opacity: root.homeOpen && !root.notifying && !root.timerAlert ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            // Linha de cima: hora e data à esquerda; bateria do celular e engrenagem à direita.
            Item {
                x: 22
                y: 16
                width: parent.width - 44
                height: 24

                Text {
                    id: homeClock
                    anchors.verticalCenter: parent.verticalCenter
                    text: config.homeClock ? root.clockTime : "Islet"
                    color: Theme.text
                    font.pixelSize: 22
                    font.weight: Font.DemiBold
                    font.features: { "tnum": 1 }
                }
                Text {
                    visible: config.homeClock
                    anchors.left: homeClock.right
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.clockDate
                    color: Theme.textSecondary
                    font.pixelSize: 13
                }

                Row {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 10

                    Row {
                        visible: config.homeBattery && root.phoneCharge >= 0
                        spacing: 4
                        anchors.verticalCenter: parent.verticalCenter
                        readonly property bool low: root.phoneCharge <= 15 && !root.phoneCharging
                        readonly property color tone: low ? Theme.red : Theme.textSecondary
                        Icon {
                            name: root.phoneCharging ? "battery-charging" : parent.low ? "battery-warning" : "device-mobile"
                            tint: parent.tone
                            size: 16
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: root.phoneCharge + "%"
                            color: parent.tone
                            font.pixelSize: 13
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    Icon {
                        name: "gear"
                        size: 18
                        tint: homeGearArea.containsMouse ? Theme.text : Theme.textSecondary
                        anchors.verticalCenter: parent.verticalCenter
                        MouseArea {
                            id: homeGearArea
                            anchors.fill: parent
                            anchors.margins: -6
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: settings.open()
                        }
                    }
                }
            }

            // "Tocando agora": clicar abre o player completo.
            Rectangle {
                visible: root.homeShowsNow
                x: 16
                y: 52
                width: parent.width - 32
                height: 48
                radius: 16   // 30 (pílula) menos a margem de 14: concêntrico
                color: Theme.fill

                MouseArea {
                    anchors.fill: parent
                    onClicked: { root.closeHome(); root.expanded = true }
                }
                ArtImage {
                    id: homeArt
                    width: 34
                    height: 34
                    radius: 17
                    disc: true
                    rotation: root.discAngle
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    source: mpris.artUrl
                }
                Column {
                    anchors.left: homeArt.right
                    anchors.leftMargin: 10
                    anchors.right: homePlay.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        width: parent.width
                        text: mpris.title
                        color: Theme.text
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    Text {
                        width: parent.width
                        text: mpris.artist
                        color: Theme.textSecondary
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }
                }
                Icon {
                    id: homePlay
                    name: mpris.playing ? "pause-fill" : "play-fill"
                    size: 20
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    MouseArea {
                        anchors.fill: parent
                        anchors.margins: -8
                        onClicked: mpris.playPause()
                    }
                }
            }
        }

        // ---- Visual compacto -------------------------------------------
        Item {
            anchors.fill: parent
            opacity: root.expanded || root.notifying || root.homeOpen || root.timerAlert || !mpris.hasPlayer ? 0 : 1
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            ArtImage {
                id: smallArt
                width: 24
                height: 24
                radius: 12
                disc: true
                rotation: root.discAngle
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                source: mpris.artUrl
            }

            // Sino vermelho com a quantidade de notificações recentes (some quando não há).
            Rectangle {
                id: bellBadge
                visible: root.notifHistory.length > 0 && !countdown.active
                anchors.right: bars.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                height: 18
                width: bellRow.implicitWidth + 12
                radius: 9
                color: Theme.red

                Row {
                    id: bellRow
                    anchors.centerIn: parent
                    spacing: 2
                    Icon {
                        name: "bell-fill"
                        size: 11
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: root.notifHistory.length
                        color: "white"
                        font.pixelSize: 12
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            MarqueeText {
                anchors.left: smallArt.right
                anchors.leftMargin: 10
                anchors.right: bellBadge.visible ? bellBadge.left : countdown.active ? compactTime.left : bars.left
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                text: mpris.title
                color: "white"
                pixelSize: 13
                active: !root.expanded
            }

            // Com timer rodando, o tempo (laranja) ocupa o lugar das barrinhas.
            Text {
                id: compactTime
                visible: countdown.active
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                text: root.fmtRemaining(countdown.remainingMs)
                color: countdown.paused ? Theme.textSecondary : Theme.orange
                font.pixelSize: 14
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
            }

            // Barrinhas que dançam enquanto toca.
            Row {
                id: bars
                visible: !countdown.active
                anchors.right: parent.right
                anchors.rightMargin: 16
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                height: 14

                Repeater {
                    model: 4
                    Rectangle {
                        id: bar
                        required property int index
                        width: 3
                        radius: 1.5
                        color: Theme.green
                        anchors.verticalCenter: parent.verticalCenter

                        // Cada barra tem um ritmo um pouco diferente (ciclo de 0,56 s + 0,14 s por barra).
                        // Pausado, volta ao repouso suavemente.
                        height: mpris.playing
                                ? 4 + 10 * (0.5 + 0.5 * Math.sin(root.phase * 2 * Math.PI / (0.56 + 0.14 * index)))
                                : 4
                        Behavior on height {
                            enabled: !mpris.playing
                            NumberAnimation { duration: root.dur(200); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut }
                        }
                    }
                }
            }
        }

        // ---- Visual de notificação --------------------------------------
        Item {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 92
            opacity: root.notifying ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(220); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            // Mensagem que aceita resposta: clicar abre o campo; só o ✕ dispensa.
            // As outras notificações continuam sumindo com um clique.
            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (root.currentNotif && root.currentNotif.reply !== null) {
                        if (root.replyTarget === null)
                            root.openReply(root.currentNotif)
                    } else {
                        root.dismissNotif()
                    }
                }
            }

            Rectangle {
                id: popCloseBtn
                visible: root.currentNotif !== null && root.currentNotif.reply !== null
                width: 28
                height: 28
                radius: 14
                color: Theme.fill
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.top: parent.top
                anchors.topMargin: 52
                z: 2
                Icon {
                    anchors.centerIn: parent
                    name: "x-bold"
                    tint: Theme.textSecondary
                    size: 12
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        if (root.replyTarget !== null)
                            root.closeReply()
                        root.dismissNotif()
                    }
                }
            }

            // Responder (só mensagens do celular que aceitam resposta).
            Rectangle {
                id: popReplyBtn
                visible: root.currentNotif !== null && root.currentNotif.reply !== null
                         && root.replyTarget === null
                width: 28
                height: 28
                radius: 14
                color: Theme.fill
                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.top: parent.top
                anchors.topMargin: 10
                z: 2
                Icon {
                    anchors.centerIn: parent
                    name: "arrow-bend-up-left-bold"
                    size: 15
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.openReply(root.currentNotif)
                }
            }

            Rectangle {
                id: notifIconBox
                width: 48
                height: 48
                radius: 12
                color: Theme.fill
                anchors.left: parent.left
                anchors.leftMargin: 18
                anchors.verticalCenter: parent.verticalCenter

                // Reserva enquanto não há ícone (ou ele não existe no tema).
                Icon {
                    anchors.centerIn: parent
                    readonly property string kind: root.currentNotif && root.currentNotif.kind ? root.currentNotif.kind : ""
                    name: kind === "battery" ? "battery-warning" : kind ? "phone-incoming-fill" : "bell-fill"
                    tint: kind ? Theme.red : Theme.text
                    size: kind ? 28 : 24
                    visible: notifIcon.status !== Image.Ready
                }
                Image {
                    id: notifIcon
                    anchors.fill: parent
                    anchors.margins: 4
                    source: root.currentNotif ? root.currentNotif.icon : ""
                    sourceSize: Qt.size(96, 96)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: false   // ícone do tema: tem que carregar na thread principal
                }
            }

            Column {
                anchors.left: notifIconBox.right
                anchors.leftMargin: 14
                anchors.right: parent.right
                anchors.rightMargin: popCloseBtn.visible ? 52 : 20
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2

                Text {
                    width: parent.width
                    text: root.currentNotif ? root.currentNotif.app : ""
                    visible: text !== ""
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: root.currentNotif ? root.currentNotif.title : ""
                    visible: text !== ""
                    color: "white"
                    font.pixelSize: 15
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: root.currentNotif ? root.currentNotif.body : ""
                    visible: text !== ""
                    color: Theme.text
                    font.pixelSize: 13
                    wrapMode: Text.Wrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
            }
        }

        // ---- Visual expandido ------------------------------------------
        Item {
            anchors.fill: parent
            opacity: root.expanded && !root.notifying && !root.homeOpen && !root.timerAlert ? 1 : 0
            visible: opacity > 0
            Behavior on opacity { NumberAnimation { duration: root.dur(220); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

            Item {
                id: mediaPane
                anchors.fill: parent
                visible: mpris.hasPlayer

                // Linha de status: bateria do celular (só se o KDE Connect informou) e engrenagem,
                // no mesmo alinhamento. A engrenagem abre o painel de configurações.
                Row {
                    id: statusRow
                    anchors.right: parent.right
                    anchors.rightMargin: 16
                    y: 16
                    height: 24
                    spacing: 10

                    Row {
                        id: batteryChip
                        visible: root.phoneCharge >= 0
                        spacing: 4
                        anchors.verticalCenter: parent.verticalCenter
                        readonly property bool low: root.phoneCharge <= 15 && !root.phoneCharging
                        readonly property color tone: low ? Theme.red : Theme.textSecondary
                        Icon {
                            name: root.phoneCharging ? "battery-charging" : batteryChip.low ? "battery-warning" : "device-mobile"
                            tint: batteryChip.tone
                            size: 16
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: root.phoneCharge + "%"
                            color: batteryChip.tone
                            font.pixelSize: 13
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    Icon {
                        id: gearButton
                        name: "gear"
                        size: 18
                        tint: gearArea.containsMouse ? Theme.text : Theme.textSecondary
                        anchors.verticalCenter: parent.verticalCenter
                        MouseArea {
                            id: gearArea
                            anchors.fill: parent
                            anchors.margins: -6
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: settings.open()
                        }
                    }
                }

            ArtImage {
                id: bigArt
                width: 104
                height: 104
                radius: 52
                disc: true
                rotation: root.discAngle
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.top: parent.top
                anchors.topMargin: 12
                source: mpris.artUrl
            }

            Column {
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: statusRow.width + 28   // a linha de status fica à direita do título
                anchors.top: parent.top
                anchors.topMargin: 16
                spacing: 2

                MarqueeText {
                    width: parent.width
                    text: mpris.title
                    color: "white"
                    pixelSize: 16
                    bold: true
                    active: root.expanded
                }
                Text {
                    width: parent.width
                    text: mpris.artist
                    visible: text !== ""   // sem artista, a linha some (o Column fecha o espaço)
                    color: Theme.textSecondary
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }

            // Barra de progresso.
            Rectangle {
                id: track
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 20
                y: 62
                height: 5
                radius: 2.5
                color: Theme.track

                Rectangle {
                    width: track.width * mpris.progress
                    height: parent.height
                    radius: 2.5
                    color: "white"
                    // Só anima com a pílula aberta: uma animação escondida ainda mantém a tela
                    // redesenhando e custava ~3 pontos de CPU com a pílula compacta.
                    Behavior on width { enabled: root.expanded; NumberAnimation { duration: 900 } }
                }
            }

            // Tempo decorrido (esquerda) e total (direita). Só aparecem quando o
            // player informa; alguns (como páginas web) não informam.
            Text {
                anchors.left: track.left
                y: 71
                color: Theme.textSecondary
                font.pixelSize: 12
                font.features: { "tnum": 1 }   // dígitos de mesma largura: o texto não "dança"
                visible: mpris.positionSeconds > 0 || mpris.lengthSeconds > 0
                text: root.formatTime(mpris.positionSeconds)
            }
            Text {
                anchors.right: track.right
                y: 71
                color: Theme.textSecondary
                font.pixelSize: 12
                font.features: { "tnum": 1 }
                visible: mpris.lengthSeconds > 0
                // Tempo que falta (como no iPhone); se a posição passar do total, mostra zero.
                text: "\u2212" + root.formatTime(Math.max(0, mpris.lengthSeconds - mpris.positionSeconds))
            }

            // Botões: anterior, tocar/pausar, próxima.
            Row {
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 58          // deixa espaço para o botão de volume
                y: 90
                opacity: root.volumeMode ? 0 : 1
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: root.dur(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }
                height: 30
                spacing: 28
                // Centraliza o conjunto na coluna.
                leftPadding: (width - (3 * 30 + 2 * 28)) / 2

                Repeater {
                    model: ["previous", "playPause", "next"]
                    Item {
                        required property string modelData
                        width: 30
                        height: 30

                        Icon {
                            anchors.centerIn: parent
                            size: parent.modelData === "playPause" ? 30 : 24
                            name: parent.modelData === "previous" ? "skip-back-fill"
                                  : parent.modelData === "next" ? "skip-forward-fill"
                                  : mpris.playing ? "pause-fill" : "play-fill"
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: mpris[parent.modelData]()
                        }
                    }
                }
            }

            // Botão de volume: alterna entre os botões e a barra de volume.
            // Só aparece se o player deixa controlar o volume.
            Item {
                id: volumeButton
                width: 30
                height: 30
                anchors.right: parent.right
                anchors.rightMargin: 20
                y: 90
                visible: mpris.volume >= 0

                VolumeIcon {
                    anchors.centerIn: parent
                    level: mpris.volume
                    color: root.volumeMode ? Theme.green : "white"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.volumeMode = !root.volumeMode
                }
            }

            // Barra de volume (arrastar ou clicar).
            Item {
                id: volumeRow
                anchors.left: bigArt.right
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 58
                y: 90
                height: 30
                opacity: root.volumeMode ? 1 : 0
                visible: opacity > 0
                Behavior on opacity { NumberAnimation { duration: root.dur(150); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

                readonly property real value: Math.max(0, mpris.volume)

                Rectangle {
                    id: volumeTrack
                    anchors.left: parent.left
                    anchors.right: percent.left
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    height: 4
                    radius: 2
                    color: Theme.track

                    Rectangle {
                        width: volumeTrack.width * volumeRow.value
                        height: parent.height
                        radius: 2
                        color: "white"
                    }
                    Rectangle {
                        width: 12
                        height: 12
                        radius: 6
                        color: "white"
                        anchors.verticalCenter: parent.verticalCenter
                        x: volumeTrack.width * volumeRow.value - width / 2
                    }
                }

                Text {
                    id: percent
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    width: 34
                    horizontalAlignment: Text.AlignRight
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    font.features: { "tnum": 1 }
                    text: Math.round(volumeRow.value * 100) + "%"
                }

                // Área de toque mais alta que a barra (4 px é difícil de acertar).
                MouseArea {
                    anchors.left: volumeTrack.left
                    anchors.right: volumeTrack.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: -8
                    anchors.rightMargin: -8
                    height: parent.height

                    function setFrom(mouseX) {
                        // mouseX é relativo a esta área; a barra começa 8 px depois.
                        mpris.setVolume((mouseX - 8) / volumeTrack.width)
                    }
                    onPressed: mouse => setFrom(mouse.x)
                    onPositionChanged: mouse => { if (pressed) setFrom(mouse.x) }
                }
            }

            }

            // Notificações recentes: fechado mostra só a mais nova, com "+N" para as
            // outras; um clique abre a lista (até 5). Clicar numa linha a dispensa e as
            // de baixo sobem.
            Column {
                id: notifList
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.right: parent.right
                anchors.rightMargin: 16
                y: mpris.hasPlayer ? 132 : 10
                spacing: 4

                Repeater {
                    model: root.notifHistory

                    Rectangle {
                        id: row
                        required property var modelData
                        required property int index
                        visible: root.historyOpen || index === 0
                        width: notifList.width
                        height: 30
                        radius: 15
                        color: Theme.fill

                        Rectangle {
                            id: rowIconBox
                            width: 20
                            height: 20
                            radius: 5
                            color: Theme.fill
                            anchors.left: parent.left
                            anchors.leftMargin: 8
                            anchors.verticalCenter: parent.verticalCenter

                            Icon {
                                anchors.centerIn: parent
                                name: row.modelData.kind === "battery" ? "battery-warning"
                                      : row.modelData.kind ? "phone-incoming-fill" : "bell-fill"
                                tint: row.modelData.kind ? Theme.red : Theme.text
                                size: 14
                                visible: rowIcon.status !== Image.Ready
                            }
                            Image {
                                id: rowIcon
                                anchors.fill: parent
                                anchors.margins: 1
                                source: row.modelData.icon
                                sourceSize: Qt.size(40, 40)
                                fillMode: Image.PreserveAspectFit
                                asynchronous: false   // ícone do tema: tem que carregar na thread principal
                            }
                        }

                        Icon {
                            id: rowReply
                            visible: row.modelData.reply !== null && root.replyTarget === null
                            anchors.right: rowBadge.visible ? rowBadge.left : parent.right
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            name: "arrow-bend-up-left-bold"
                            size: 14
                            z: 2
                            MouseArea {
                                anchors.fill: parent
                                anchors.margins: -6
                                onClicked: root.openReply(row.modelData)
                            }
                        }

                        Item {
                            id: rowBadge
                            anchors.right: parent.right
                            anchors.rightMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            // "+N" na primeira linha fechada; "✕" (dispensar) com a lista aberta
                            // ou quando só há uma notificação.
                            readonly property bool isClose: root.historyOpen || root.notifHistory.length === 1
                            visible: isClose || (row.index === 0 && root.notifHistory.length > 1)
                            width: isClose ? 12 : badgeText.implicitWidth
                            height: 16
                            z: 2
                            Text {
                                id: badgeText
                                visible: !rowBadge.isClose
                                anchors.centerIn: parent
                                text: "+" + (root.notifHistory.length - 1)
                                color: Theme.textSecondary
                                font.pixelSize: 12
                            }
                            Icon {
                                visible: rowBadge.isClose
                                anchors.centerIn: parent
                                name: "x-bold"
                                tint: Theme.textSecondary
                                size: 12
                            }
                            MouseArea {
                                anchors.fill: parent
                                anchors.margins: -8
                                enabled: rowBadge.isClose
                                onClicked: root.removeHistoryAt(row.index)
                            }
                        }

                        Text {
                            anchors.left: rowIconBox.right
                            anchors.leftMargin: 8
                            anchors.right: rowReply.visible ? rowReply.left : (rowBadge.visible ? rowBadge.left : parent.right)
                            anchors.rightMargin: 10
                            anchors.verticalCenter: parent.verticalCenter
                            textFormat: Text.PlainText
                            maximumLineCount: 1
                            // "Título · corpo" numa linha só.
                            // Chamada perdida: diz o que é ("Chamada perdida · Mãe · número").
                            text: (row.modelData.kind ? row.modelData.app + "  ·  " : "")
                                  + row.modelData.title + (row.modelData.body !== "" ? "  ·  " + row.modelData.body : "")
                            color: Theme.text
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (!root.historyOpen && root.notifHistory.length > 1)
                                    root.historyOpen = true
                                else if (row.modelData.reply !== null)
                                    root.openReply(row.modelData)      // mensagem: abre a resposta
                                else
                                    root.removeHistoryAt(row.index)    // as outras: clicar dispensa
                            }
                        }
                    }
                }
            }
        }

        // ---- Mensagem inteira que está sendo respondida -------------------
        // A linha da lista corta o texto com "…"; aqui dá pra ler tudo antes de responder.
        // Mensagem muito grande rola com a roda do mouse.
        Flickable {
            id: replyPreview
            visible: root.replyTarget !== null
            anchors.left: parent.left
            anchors.leftMargin: 20
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.bottom: replyBar.top
            anchors.bottomMargin: 10
            height: root.replyTarget !== null ? Math.min(previewColumn.implicitHeight + 6, 190) : 0
            contentWidth: width
            contentHeight: previewColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            topMargin: 4
            bottomMargin: 2
            // Cada resposta nova começa lendo do topo da mensagem.
            Connections {
                target: root
                function onReplyTargetChanged() { replyPreview.contentY = -replyPreview.topMargin }
            }

            Column {
                id: previewColumn
                width: replyPreview.width
                spacing: 2

                Text {
                    width: parent.width
                    text: root.replyTarget ? root.replyTarget.title : ""
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    width: parent.width
                    text: root.replyTarget ? root.replyTarget.body : ""
                    color: Theme.text
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }
            }
        }

        // ---- Barra de resposta (base da pílula) -------------------------
        Rectangle {
            id: replyBar
            visible: root.replyTarget !== null
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: parent.right
            anchors.rightMargin: 16
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 12
            height: 34
            radius: 17
            color: Theme.fill
            border.width: 1
            border.color: replyInput.activeFocus ? Theme.blue : Theme.hairline

            Text {
                id: replyHint
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                visible: replyInput.text === "" && !root.replySent
                text: root.replyTarget ? "Responder a " + root.replyTarget.title + "…" : ""
                color: Theme.textSecondary
                font.pixelSize: 13
                width: parent.width - 60
                elide: Text.ElideRight
            }

            TextInput {
                id: replyInput
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.right: sendBtn.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                visible: !root.replySent
                color: "white"
                font.pixelSize: 13
                selectionColor: "#44ffffff"
                clip: true
                onAccepted: root.sendReplyText(text)
                Keys.onEscapePressed: {
                    // Esc fecha o campo e já recolhe a ilha (sem esperar os temporizadores).
                    root.closeReply()
                    root.dismissNotif()
                    root.expanded = false
                }
                onTextChanged: replyIdleTimer.restart()
                // limpa o campo a cada resposta nova
                Connections {
                    target: root
                    function onReplyTargetChanged() { replyInput.text = "" }
                }
            }

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                visible: root.replySent
                text: "Enviado ✓"
                color: Theme.green
                font.pixelSize: 13
            }

            Rectangle {
                id: sendBtn
                visible: !root.replySent
                width: 26
                height: 26
                radius: 13
                anchors.right: parent.right
                anchors.rightMargin: 4
                anchors.verticalCenter: parent.verticalCenter
                color: replyInput.text.trim() !== "" ? Theme.blue : Theme.fill
                Icon {
                    anchors.centerIn: parent
                    name: "arrow-up-bold"
                    size: 14
                    tint: replyInput.text.trim() !== "" ? Theme.text : Theme.textSecondary
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: root.sendReplyText(replyInput.text)
                }
            }
        }
    }
}

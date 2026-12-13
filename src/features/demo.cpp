// SPDX-License-Identifier: GPL-3.0-or-later
#include "features/demo.h"

#include "sources/kdeconnect.h"
#include "sources/notifications.h"

namespace {
const QString kDevice = QStringLiteral("demo");
}

Demo::Demo(QObject *parent)
    : QObject(parent)
{
    m_stepTimer.setSingleShot(true);
    connect(&m_stepTimer, &QTimer::timeout, this, &Demo::next);
}

void Demo::start()
{
    if (!m_notifications || !m_phone) {
        qWarning("islet: demo sem as fontes ligadas; nada a mostrar.");
        return;
    }
    buildSteps();
    m_index = 0;
    m_stepTimer.start(m_steps[0].delayMs);
}

// Os tempos deixam cada cartão aparecer inteiro (a ilha abre por ~5 s) antes do próximo.
void Demo::buildSteps()
{
    auto *n = m_notifications;
    auto *p = m_phone;
    auto *t = m_timer;
    m_steps = {
        {1500, "notificação do PC", [n] {
             emit n->received(QStringLiteral("Firefox"), QString(), QStringLiteral("Download concluído"),
                              QStringLiteral("relatorio-final.pdf foi salvo em Downloads."), false, false);
         }, "notification"},
        {7000, "mensagem do celular, com resposta", [p] {
             emit p->posted(kDevice, QStringLiteral("1"), QStringLiteral("WhatsApp"), QString(),
                            QStringLiteral("Ana Souza"), QStringLiteral("Vamos almoçar hoje? Achei um lugar novo perto do trabalho."),
                            true, false, false);
         }, "message"},
        {7000, "chamada recebida", [p] {
             emit p->call(kDevice, QStringLiteral("callReceived"), QStringLiteral("+55 65 99999-0000"),
                          QStringLiteral("Mãe"));
         }, "call"},
        {6000, "chamada atendida (o cartão some)", [p] {
             emit p->call(kDevice, QStringLiteral("callEnded"), QString(), QString());
         }, "call-ended"},
        {2000, "chamada perdida", [p] {
             emit p->call(kDevice, QStringLiteral("missedCall"), QStringLiteral("+55 65 3333-1111"), QString());
         }, "missed-call"},
        {7000, "bateria do celular em 80% (só anota)", [p] { emit p->battery(kDevice, 80, false); }, "battery-80"},
        {1000, "bateria baixa: 18%", [p] { emit p->battery(kDevice, 18, false); }, "battery-low"},
        {7000, "notificação urgente", [n] {
             emit n->received(QStringLiteral("Sistema"), QString(), QStringLiteral("Disco quase cheio"),
                              QStringLiteral("Restam 2 GB na partição /home."), false, true);
         }, "urgent"},
        {7000, "bateria carregando: 18% no carregador", [p] { emit p->battery(kDevice, 18, true); }, "charging"},
        {6000, "início (Home) com a música que estiver tocando", [this] { emit homeRequested(); }, "home"},
        {7000, "player expandido", [this] { emit playerRequested(); }, "player"},
        {6000, "timer de 8 s (se você não tiver um rodando)", [t] {
             if (t && !t->active() && !t->finished())
                 t->startSeconds(8, QStringLiteral("Massa"));
         }, "timer", 12000},
        {11000, "fecha o aviso de timer acabado", [t] {
             if (t && t->finished())
                 t->dismiss();
         }, "timer-closed"},
        {6000, "outra mensagem do celular, com resposta", [p] {
             emit p->posted(kDevice, QStringLiteral("2"), QStringLiteral("WhatsApp"), QString(),
                            QStringLiteral("Bruno"), QStringLiteral("Chegou o orçamento? Preciso fechar hoje."),
                            true, false, false);
         }, "message-2"},
        {2000, "abre o campo de resposta", [this] { emit replyRequested(); }, "reply-open"},
        {5000, "fecha o campo de resposta", [this] { emit replyDismissed(); }, "reply-closed"},
        {5000, "player expandido de novo", [this] { emit playerRequested(); }, "player-again"},
        {2000, "abre a lista de recentes", [this] { emit historyRequested(); }, "recents"},
        {2000, "responde uma mensagem pela lista de recentes (a lista some, a barra cabe)", [this] { emit historyReplyRequested(); }, "recents-reply"},
        {3000, "fecha a resposta e a lista volta", [this] { emit replyDismissed(); }, "recents-reply-closed"},
        {6000, "notificação com código de verificação (botão Copiar)", [n] {
             emit n->received(QStringLiteral("Mensagens"), QString(), QStringLiteral("Banco Alfa"),
                              QStringLiteral("Seu código de verificação é 482913. Não compartilhe."), false, false);
         }, "code"},
        {6000, "notificação com link (botão Abrir)", [n] {
             emit n->received(QStringLiteral("Mensagens"), QString(), QStringLiteral("Loja Beta"),
                              QStringLiteral("Seu pedido saiu para entrega. Rastreie em https://rastreio.beta.example/8F3K2"), false, false);
         }, "link"},
        // 8 s: o cartão anterior tem texto longo e fica pouco mais de 6; com menos, este espera na
        // fila e o quadro do teste visual sai com a entrada ainda terminando (texto em cinza).
        {8000, "mensagem do celular com link, para responder", [p] {
             emit p->posted(kDevice, QStringLiteral("3"), QStringLiteral("Instagram"), QString(),
                            QStringLiteral("Carla"), QStringLiteral("olha esse video https://exemplo.example/status/2131394754/video/1?a=je1SpI9R&s=08 sera da serie nova"),
                            true, false, false);
         }, "message-link"},
        {2000, "abre o campo de resposta (o link ganha botão Abrir)", [this] { emit replyRequested(); }, "reply-link-open"},
        {4000, "fecha o campo de resposta", [this] { emit replyDismissed(); }, "reply-link-closed"},
        // Novos estados entram no fim, para os quadros antigos não mudarem de nome.
        {6000, "início com a linha do timer aberta", [this] { emit homeRequested(); emit homeSectionRequested(QStringLiteral("timer")); }, "home-timer"},
        {6000, "início com a linha do foco aberta", [this] { emit homeRequested(); emit homeSectionRequested(QStringLiteral("focus")); }, "home-focus"},
        {6000, "foco em contagem", [this] { emit homeCloseRequested(); emit focusDemoRequested(true); emit homeRequested(); }, "focus-running"},
        {6000, "compacta com foco", [this] { emit homeCloseRequested(); }, "focus-compact"},
        {4000, "cancela o foco", [this] { emit focusDemoRequested(false); }, "focus-off"},
    };
}

void Demo::runStep()
{
    const Step &step = m_steps[m_index];
    qInfo("islet demo: %zu/%zu %s", m_index + 1, m_steps.size(), step.name);
    m_lastKey = QString::fromLatin1(step.key);
    m_lastAfterMs = step.afterMs;
    m_injecting = true;   // os sinais são síncronos: os handlers do QML rodam dentro do run()
    step.run();
    m_injecting = false;
    ++m_index;
}

void Demo::next()
{
    runStep();
    if (m_index < m_steps.size())
        m_stepTimer.start(m_steps[m_index].delayMs);
    else
        qInfo("islet demo: fim da sequência.");
}

bool Demo::advance()
{
    if (m_index >= m_steps.size())
        return false;
    runStep();
    return true;
}

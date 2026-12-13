// SPDX-License-Identifier: GPL-3.0-or-later
//
// O modo `islet --demo`: dispara, um atrás do outro, avisos falsos pelos mesmos
// sinais das fontes de verdade, para ver cada estado da ilha sem depender do dia.
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include "features/countdown.h"
#include "sources/kdeconnect.h"
#include "sources/notifications.h"

#include <functional>
#include <vector>


class Demo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // As fontes onde a demo "injeta" os avisos. Quem cria a demo diz quais são.
    Q_PROPERTY(NotificationMonitor *notifications READ notifications WRITE setNotifications)
    Q_PROPERTY(KdeConnectBridge *phone READ phone WRITE setPhone)
    Q_PROPERTY(Countdown *timer READ timer WRITE setTimer)
    // Verdadeiro só enquanto a demo emite um aviso falso. O QML, em modo demo, ignora o que
    // chega das fontes de verdade fora desse momento (senão a mensagem real do celular
    // aparece no meio da sequência).
    Q_PROPERTY(bool injecting READ injecting)

public:
    explicit Demo(QObject *parent = nullptr);

    NotificationMonitor *notifications() const { return m_notifications; }
    KdeConnectBridge *phone() const { return m_phone; }
    void setNotifications(NotificationMonitor *source) { m_notifications = source; }
    void setPhone(KdeConnectBridge *source) { m_phone = source; }
    Countdown *timer() const { return m_timer; }
    void setTimer(Countdown *timer) { m_timer = timer; }
    bool injecting() const { return m_injecting; }

    // Começa a sequência (uma vez). Não faz nada sem as duas fontes.
    Q_INVOKABLE void start();

    // Para o modo --snapshot: em vez de seguir os tempos, quem chama avança um passo por vez.
    void takeManualControl() { m_stepTimer.stop(); }
    bool advance();                                  // roda o próximo passo; false quando acabou
    // Espera (ms) que a demo faria antes do próximo passo; 0 se não há mais passos.
    int nextDelayMs() const { return m_index < m_steps.size() ? m_steps[m_index].delayMs : 0; }
    QString lastKey() const { return m_lastKey; }    // nome estável do passo (vira nome de arquivo)
    // Se > 0, o passo tem um segundo quadro, tirado quando o timer termina (espera no máximo isso).
    int lastAfterMs() const { return m_lastAfterMs; }
    bool timerFinished() const { return m_timer && m_timer->finished(); }

signals:
    // Pedidos para a interface (abre o início, abre o player). A demo não controla o
    // player de música do usuário: mostra o que ele já está tocando.
    void homeRequested();
    void homeCloseRequested();
    void homeSectionRequested(const QString &section);
    void focusDemoRequested(bool on);
    void playerRequested();
    void replyRequested();   // abre o campo de resposta na mensagem que está na tela
    void replyDismissed();   // fecha o campo de resposta
    void historyRequested(); // abre a lista de recentes
    void historyReplyRequested(); // abre a resposta de uma mensagem da lista de recentes

private:
    struct Step {
        int delayMs;                  // espera depois do passo anterior
        const char *name;             // aparece no log, para conferir o que a ilha deveria mostrar
        std::function<void()> run;
        const char *key;              // nome curto e sem acento, usado nos arquivos do --snapshot
        int afterMs = 0;              // no --snapshot, um segundo quadro quando o timer acaba (espera no máximo isso; 0 = não)
    };

    void buildSteps();
    void runStep();
    void next();

    NotificationMonitor *m_notifications = nullptr;
    KdeConnectBridge *m_phone = nullptr;
    Countdown *m_timer = nullptr;       // o timer de verdade (a demo só começa um se não houver outro)
    std::vector<Step> m_steps;
    size_t m_index = 0;
    bool m_injecting = false;
    QString m_lastKey;
    int m_lastAfterMs = 0;
    QTimer m_stepTimer;
};

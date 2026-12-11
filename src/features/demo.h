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

signals:
    // Pedidos para a interface (abre o início, abre o player). A demo não controla o
    // player de música do usuário: mostra o que ele já está tocando.
    void homeRequested();
    void playerRequested();
    void replyRequested();   // abre o campo de resposta na mensagem que está na tela
    void replyDismissed();   // fecha o campo de resposta
    void historyRequested(); // abre a lista de recentes

private:
    struct Step {
        int delayMs;                  // espera depois do passo anterior
        const char *name;             // aparece no log, para conferir o que a ilha deveria mostrar
        std::function<void()> run;
    };

    void buildSteps();
    void next();

    NotificationMonitor *m_notifications = nullptr;
    KdeConnectBridge *m_phone = nullptr;
    Countdown *m_timer = nullptr;       // o timer de verdade (a demo só começa um se não houver outro)
    std::vector<Step> m_steps;
    size_t m_index = 0;
    bool m_injecting = false;
    QTimer m_stepTimer;
};

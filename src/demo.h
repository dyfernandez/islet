// SPDX-License-Identifier: GPL-3.0-or-later
//
// O modo `islet --demo`: dispara, um atrás do outro, avisos falsos pelos mesmos
// sinais das fontes de verdade, para ver cada estado da ilha sem depender do dia.
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include "kdeconnect.h"
#include "notifications.h"

#include <functional>
#include <vector>


class Demo : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // As fontes onde a demo "injeta" os avisos. Quem cria a demo diz quais são.
    Q_PROPERTY(NotificationMonitor *notifications READ notifications WRITE setNotifications)
    Q_PROPERTY(KdeConnectBridge *phone READ phone WRITE setPhone)

public:
    explicit Demo(QObject *parent = nullptr);

    NotificationMonitor *notifications() const { return m_notifications; }
    KdeConnectBridge *phone() const { return m_phone; }
    void setNotifications(NotificationMonitor *source) { m_notifications = source; }
    void setPhone(KdeConnectBridge *source) { m_phone = source; }

    // Começa a sequência (uma vez). Não faz nada sem as duas fontes.
    Q_INVOKABLE void start();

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
    std::vector<Step> m_steps;
    size_t m_index = 0;
    QTimer m_timer;
};

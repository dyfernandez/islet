// SPDX-License-Identifier: GPL-3.0-or-later
//
// Um aviso da ilha (notificação do PC ou do celular, chamada, bateria baixa), do jeito
// que as regras do core o enxergam.
#pragma once

#include <QString>
#include <QVariantMap>
#include <QtGlobal>

struct Notification
{
    QString app;
    QString icon;
    QString title;
    QString body;
    QString kind;            // "" comum, "call", "missed" ou "battery"
    bool critical = false;   // o app marcou como urgente
    bool hasReply = false;   // dá para responder (mensagem do celular)
    QString replyDevice;
    QString replyId;
    QString phoneId;         // "dispositivo/id" no celular; vazio se veio do PC
    qint64 time = 0;         // quando chegou (ms desde 1970)
    int level = -1;          // só no aviso de bateria: a carga (0 a 100); -1 nos outros

    // Quem espera na fila passa na frente por nível; dentro do mesmo nível vale a ordem
    // de chegada. Ninguém interrompe o que já está na tela (só a chamada, que fura).
    //   5 chamada tocando  >  4 mensagem que dá pra responder e chamada perdida
    //   >  3 bateria baixa e aviso crítico  >  2 notificação comum
    int priority() const;

    // A ponte com o QML, que ainda trabalha com objetos soltos ({ app, title, reply: {...} }).
    static Notification fromVariantMap(const QVariantMap &map);
    QVariantMap toVariantMap() const;
};

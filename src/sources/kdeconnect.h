// SPDX-License-Identifier: GPL-3.0-or-later
//
// Notificações do celular pelo KDE Connect, direto do daemon dele (D-Bus).
// Diferente da cópia que o Plasma mostra, aqui vem o `replyId`: com ele dá pra
// responder a conversa (WhatsApp, Telegram...) sem pegar o celular.

#pragma once

#include <QObject>
#include <QSet>
#include <QString>
#include <QtQml/qqmlregistration.h>

class KdeConnectBridge : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(KdeConnect)

public:
    explicit KdeConnectBridge(QObject *parent = nullptr);

    // Manda a resposta de uma notificação com `replyId`. Quem chama garante que
    // foi o usuário quem escreveu e mandou.
    Q_INVOKABLE void sendReply(const QString &device, const QString &id, const QString &message);

signals:
    // icon já vem pronto para Image.source (pode ser vazio). silent=true com o
    // Não Perturbe ligado; initial=true se já estava no celular quando a ilha subiu.
    // Nos dois casos vai pro histórico sem abrir a ilha, mas só o silent é furado por VIP.
    void posted(const QString &device, const QString &id, const QString &app, const QString &icon,
                const QString &title, const QString &text, bool canReply, bool silent, bool initial);
    void removed(const QString &device, const QString &id);
    // Chamada da linha do celular. event: "callReceived" (tocando), "missedCall" (perdida);
    // qualquer outro (ex.: atendida) quer dizer que parou de tocar. name pode vir vazio.
    void call(const QString &device, const QString &event, const QString &number, const QString &name);
    // Bateria do aparelho: charge de 0 a 100, charging = ligado no carregador.
    void battery(const QString &device, int charge, bool charging);

private slots:
    void refreshDevices();

private:
    friend class KdeConnectDeviceWatcher;
    void watch(const QString &device);
    // initial=true: já estava na tela do celular quando o Islet subiu (vai só pro histórico).
    void load(const QString &device, const QString &id, bool initial = false);

    QSet<QString> m_watched;
};

// Um por aparelho: recebe os sinais do plugin de notificações dele.
class KdeConnectDeviceWatcher : public QObject
{
    Q_OBJECT
public:
    KdeConnectDeviceWatcher(KdeConnectBridge *bridge, const QString &device);

public slots:
    void notificationPosted(const QString &id);
    void notificationUpdated(const QString &id);
    void notificationRemoved(const QString &id);
    void callReceived(const QString &event, const QString &number, const QString &name);
    void batteryRefreshed(bool charging, int charge);

private:
    KdeConnectBridge *m_bridge;
    QString m_device;
};

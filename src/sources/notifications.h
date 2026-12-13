// SPDX-License-Identifier: GPL-3.0-or-later
//
// Escuta as notificações do desktop (org.freedesktop.Notifications.Notify) sem
// tomar o lugar do Plasma: ele continua dono do serviço, com histórico e Não
// Perturbe; o Islet só recebe uma cópia de cada chamada.
//
// Como o Qt D-Bus só entrega "sinais" (não chamadas de método) a quem escuta,
// usamos o `busctl monitor` do systemd, que já é requisito do serviço do Islet.
// Cada chamada chega como uma linha de JSON.

#pragma once

#include <QObject>
#include <QProcess>
#include <QQuickImageProvider>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace islet {
// O Plasma está com o Não Perturbe ligado? Se não souber, considera desligado.
bool doNotDisturb();
}

class NotificationMonitor : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Notifications)

public:
    explicit NotificationMonitor(QObject *parent = nullptr);
    // Para quem precisa saber fora da chegada de um aviso (o adiado que volta).
    Q_INVOKABLE bool doNotDisturb() const { return islet::doNotDisturb(); }
    ~NotificationMonitor() override;

signals:
    // icon já vem pronto para usar em Image.source (pode ser vazio).
    // silent=true com o Não Perturbe ligado: guarda no histórico, mas não abre a ilha.
    // critical: o app marcou como urgente (urgência crítica).
    void received(const QString &app, const QString &icon, const QString &title, const QString &body,
                  bool silent, bool critical);
    // O KDE Connect fechou o aviso de "chamada recebida": a chamada parou de tocar (foi
    // atendida, recusada ou caiu). O celular não manda um aviso próprio disso.
    void callStopped();

private slots:
    void start();
    void onReadyRead();

private:
    void handleLine(const QByteArray &line);

    // Acompanha o aviso de chamada que o KDE Connect cria no Plasma: o Notify devolve o id
    // dele (no method_return); quando alguém chama CloseNotification com esse id, acabou.
    QString m_pendingCallKey;   // "remetente|cookie" do Notify de chamada, esperando o id
    qint64 m_callNotificationId = -1;

    QProcess m_process;
    QTimer m_restartTimer;
    QByteArray m_buffer;
    bool m_quitting = false;
};

// Entrega ícones do tema do sistema para o QML: image://icon/<nome>.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

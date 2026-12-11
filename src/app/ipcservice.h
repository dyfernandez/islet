// SPDX-License-Identifier: GPL-3.0-or-later
//
// Os comandos que a ilha aceita de fora (linha de comando, atalhos do KDE e o painel),
// expostos no D-Bus como org.islet.Islet em /Islet.
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class Countdown;

class IpcService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.islet.Islet")

public:
    explicit IpcService(Countdown *countdown, QObject *parent = nullptr);

    // `islet --timer 10m "massa"`: começa um timer. false se a duração não for entendida.
    Q_INVOKABLE bool startTimer(const QString &spec, const QString &label);
    // `islet --toggle`: abre ou fecha o início.
    Q_INVOKABLE void toggleHome();
    // `islet --settings`: pede o painel de configurações.
    Q_INVOKABLE void open();
    // Botão "Notificação de teste" do painel: manda uma notificação de verdade ao desktop.
    Q_INVOKABLE void testNotification();

    // Reserva o nome org.islet.Islet: só uma ilha por sessão. false se já existe outra.
    static bool claimName();
    // Passa a aceitar chamadas em /Islet.
    void publish();
    // Pede `method` à ilha que já está rodando. false se não há nenhuma.
    static bool askRunning(const QString &method, const QVariantList &arguments = {});

signals:
    void homeToggleRequested();
    void settingsRequested();

private:
    Countdown *m_countdown;
};

// SPDX-License-Identifier: GPL-3.0-or-later
//
// O fluxo dos avisos na ilha: qual está na tela, quanto tempo fica, e quem espera a vez.
#pragma once

#include "core/priorityqueue.h"

#include <QObject>
#include <QTimer>
#include <QVariant>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class NotificationFlow : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // O aviso na tela, como objeto solto para o QML (null quando não há).
    Q_PROPERTY(QVariant current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool notifying READ notifying NOTIFY currentChanged)
    // Com o mouse em cima o aviso continua na tela (menos a chamada tocando, que tem fim próprio).
    Q_PROPERTY(bool hovering READ hovering WRITE setHovering NOTIFY holdChanged)
    // Com a resposta aberta o aviso nunca passa.
    Q_PROPERTY(bool replying READ replying WRITE setReplying NOTIFY holdChanged)

public:
    static constexpr int kBaseMs = 5000;        // quanto um aviso curto fica
    static constexpr int kExtraMaxMs = 4000;    // e até quanto a mais se o texto for longo
    static constexpr int kCallRingingMs = 45000;   // rede de segurança se o fim da chamada não vier

    // `gapMs`: a pausa entre um aviso e o próximo (a pílula encolhe e já abre a outra).
    explicit NotificationFlow(QObject *parent = nullptr, int gapMs = 450);

    QVariant current() const;
    bool notifying() const { return m_notifying; }
    bool hovering() const { return m_hovering; }
    bool replying() const { return m_replying; }
    void setHovering(bool v) { if (m_hovering != v) { m_hovering = v; emit holdChanged(); } }
    void setReplying(bool v) { if (m_replying != v) { m_replying = v; emit holdChanged(); } }
    int waitingCount() const { return m_waiting.size(); }

    // 5 s, mais 40 ms por caractere acima de 60 (até +4 s).
    static int showDurationMs(const QString &title, const QString &body);

    // Um aviso novo: abre agora se a ilha está livre; senão espera a vez.
    Q_INVOKABLE void offer(const QVariantMap &notification);
    // Chamada tocando: passa na frente de tudo e o que estava na tela volta para a fila.
    Q_INVOKABLE void showCall(const QVariantMap &call);
    // Troca o aviso da tela por outra cópia (chegou por outro caminho).
    Q_INVOKABLE void replaceCurrent(const QVariantMap &notification);
    // Tira o aviso da tela e, se tem fila, abre o próximo depois de uma pausa.
    Q_INVOKABLE void dismiss();
    // A chamada parou de tocar: tira o cartão, mas só se for ele que está na tela.
    Q_INVOKABLE void endCall();
    // O celular limpou a notificação: some da fila e, se `dismissCurrent`, da tela também.
    Q_INVOKABLE void removeByPhoneId(const QString &phoneId, bool dismissCurrent);
    // Recomeça a contar o tempo do aviso na tela.
    Q_INVOKABLE void rearm(int ms);
    Q_INVOKABLE void stopTimer() { m_showTimer.stop(); }

signals:
    void currentChanged();
    void holdChanged();

private:
    void show(const QVariantMap &notification);
    void onShowTimeout();

    QVariantMap m_current;
    bool m_notifying = false;
    bool m_hovering = false;
    bool m_replying = false;
    PriorityQueue m_waiting;
    QTimer m_showTimer;   // quanto o aviso fica
    QTimer m_nextTimer;   // a pausa até o próximo
};

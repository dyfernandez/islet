// SPDX-License-Identifier: GPL-3.0-or-later
//
// Os avisos recentes (os últimos 5, por 30 minutos), com a regra que impede o mesmo aviso
// de aparecer duas vezes.
#pragma once

#include "core/notification.h"

#include <QList>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

class History : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // A mais nova primeiro, como objetos soltos para o QML.
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    // O que aconteceu com um aviso novo.
    enum Outcome {
        Added,       // entrou no histórico: quem chamou decide se mostra
        Merged,      // já tinha chegado por outro caminho (celular e navegador); trocou a cópia antiga
        Unchanged,   // o celular só reenviou a mesma notificação sem texto novo
        Duplicate,   // cópia de algo que acabou de chegar; ignora
    };
    Q_ENUM(Outcome)

    static constexpr int kMaxEntries = 5;
    static constexpr qint64 kKeepMs = 30 * 60 * 1000;   // some do histórico depois de 30 min
    static constexpr qint64 kSameMs = 8000;             // "acabou de chegar" = menos de 8 s

    explicit History(QObject *parent = nullptr);
    // `clock` devolve o "agora" em ms (os testes passam um relógio falso).
    explicit History(std::function<qint64()> clock, QObject *parent = nullptr);

    int count() const { return int(m_items.size()); }
    QVariantList items() const;
    const QList<Notification> &entries() const { return m_items; }

    Outcome add(const Notification &notification);
    // Tira o que passou de 30 minutos.
    Q_INVOKABLE void prune();
    Q_INVOKABLE void removeAt(int index);
    // O celular limpou a notificação (você leu lá, ou respondeu): some daqui também.
    Q_INVOKABLE void removeByPhoneId(const QString &phoneId);
    // Tira o aviso com o mesmo título e texto (o que foi adiado).
    Q_INVOKABLE void remove(const QVariantMap &notification);
    // O adiado que volta: entra de novo mesmo que já esteja na lista, para o cartão abrir.
    Q_INVOKABLE Outcome remind(const QVariantMap &notification);

    // Para o QML (que trabalha com objetos soltos). Devolve um Outcome.
    Q_INVOKABLE int push(const QVariantMap &notification) { return add(Notification::fromVariantMap(notification)); }

signals:
    void changed();

private:
    static bool sameText(const Notification &a, const Notification &b);

    QList<Notification> m_items;   // a mais nova primeiro
    std::function<qint64()> m_clock;
};

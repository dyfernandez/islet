// SPDX-License-Identifier: GPL-3.0-or-later
//
// A fila de espera dos avisos da ilha: guarda os que chegaram enquanto outro aparece e
// entrega primeiro os de maior prioridade.
#pragma once

#include "core/notification.h"

#include <QList>
#include <QObject>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class PriorityQueue : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool empty READ isEmpty NOTIFY changed)

public:
    // Cabem `maxSize` avisos; cheia, sai o de menor prioridade (entre iguais, o mais novo).
    explicit PriorityQueue(QObject *parent = nullptr, int maxSize = 5);

    bool isEmpty() const { return m_items.isEmpty(); }
    int size() const { return int(m_items.size()); }

    void enqueue(const Notification &notification);
    // O próximo a aparecer. Fila vazia: um aviso vazio.
    Notification takeFirst();
    // O celular limpou a notificação: tira da fila também.
    Q_INVOKABLE void removeByPhoneId(const QString &phoneId);

    // Para o QML (que trabalha com objetos soltos).
    Q_INVOKABLE void enqueue(const QVariantMap &notification) { enqueue(Notification::fromVariantMap(notification)); }
    Q_INVOKABLE QVariantMap takeFirstMap() { return takeFirst().toVariantMap(); }

signals:
    void changed();

private:
    QList<Notification> m_items;
    int m_maxSize;
};

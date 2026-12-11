// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/priorityqueue.h"

PriorityQueue::PriorityQueue(QObject *parent, int maxSize)
    : QObject(parent)
    , m_maxSize(maxSize)
{
}

void PriorityQueue::enqueue(const Notification &notification)
{
    // Entra antes do primeiro de prioridade menor; entre iguais vale a ordem de chegada.
    qsizetype at = m_items.size();
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).priority() < notification.priority()) {
            at = i;
            break;
        }
    }
    m_items.insert(at, notification);
    if (m_items.size() > m_maxSize)
        m_items.removeLast();   // fila cheia: sai a de menor prioridade (entre iguais, a mais nova)
    emit changed();
}

Notification PriorityQueue::takeFirst()
{
    if (m_items.isEmpty())
        return {};
    const Notification first = m_items.takeFirst();
    emit changed();
    return first;
}

void PriorityQueue::removeByPhoneId(const QString &phoneId)
{
    const qsizetype before = m_items.size();
    m_items.removeIf([&](const Notification &n) { return n.phoneId == phoneId; });
    if (m_items.size() != before)
        emit changed();
}

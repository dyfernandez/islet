// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/history.h"

#include <QDateTime>

History::History(QObject *parent)
    : History([] { return QDateTime::currentMSecsSinceEpoch(); }, parent)
{
}

History::History(std::function<qint64()> clock, QObject *parent)
    : QObject(parent)
    , m_clock(std::move(clock))
{
}

QVariantList History::items() const
{
    QVariantList list;
    list.reserve(m_items.size());
    for (const Notification &n : m_items)
        list << n.toVariantMap();
    return list;
}

// Mesma mensagem chegando por dois caminhos (celular e navegador) vira uma só.
bool History::sameText(const Notification &a, const Notification &b)
{
    return a.title == b.title && a.body == b.body;
}

History::Outcome History::add(const Notification &n)
{
    const auto fresh = [&](const Notification &h) { return n.time - h.time < kSameMs; };

    if (!n.phoneId.isEmpty()) {
        // A mesma notificação do celular, atualizada (chegou mensagem nova nela).
        for (Notification &h : m_items) {
            if (h.phoneId == n.phoneId && sameText(h, n)) {
                // nada novo: só garante que a resposta continua valendo
                h.hasReply = n.hasReply;
                h.replyDevice = n.replyDevice;
                h.replyId = n.replyId;
                emit changed();
                return Unchanged;
            }
        }
        // Já chegou antes por outro caminho (ex.: navegador)? Junta, sem abrir de novo.
        for (qsizetype i = 0; i < m_items.size(); ++i) {
            const Notification &h = m_items.at(i);
            if (h.phoneId.isEmpty() && sameText(h, n) && fresh(h)) {
                m_items.removeAt(i);
                m_items.prepend(n);
                emit changed();
                return Merged;
            }
        }
        m_items.removeIf([&](const Notification &h) { return h.phoneId == n.phoneId; });
    } else {
        for (const Notification &h : std::as_const(m_items)) {
            if (sameText(h, n) && fresh(h))
                return Duplicate;   // cópia de algo que acabou de chegar
        }
    }

    m_items.prepend(n);
    while (m_items.size() > kMaxEntries)
        m_items.removeLast();
    prune();
    emit changed();
    return Added;
}

void History::prune()
{
    const qint64 limit = m_clock() - kKeepMs;
    const qsizetype before = m_items.size();
    m_items.removeIf([&](const Notification &n) { return n.time <= limit; });
    if (m_items.size() != before)
        emit changed();
}

void History::removeAt(int index)
{
    if (index < 0 || index >= m_items.size())
        return;
    m_items.removeAt(index);
    emit changed();
}

void History::removeByPhoneId(const QString &phoneId)
{
    const qsizetype before = m_items.size();
    m_items.removeIf([&](const Notification &n) { return n.phoneId == phoneId; });
    if (m_items.size() != before)
        emit changed();
}

void History::remove(const QVariantMap &notification)
{
    const Notification target = Notification::fromVariantMap(notification);
    if (m_items.removeIf([&](const Notification &h) { return sameText(h, target); }) > 0)
        emit changed();
}

History::Outcome History::remind(const QVariantMap &notification)
{
    const Notification target = Notification::fromVariantMap(notification);
    // Sem a cópia antiga na lista, o add() não tem como tomar o lembrete por repetido.
    m_items.removeIf([&](const Notification &h) {
        return sameText(h, target) || (!target.phoneId.isEmpty() && h.phoneId == target.phoneId);
    });
    return add(target);
}

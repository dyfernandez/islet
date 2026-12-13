// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/snoozebox.h"

#include <QDateTime>

SnoozeBox::SnoozeBox(QObject *parent)
    : SnoozeBox([] { return QDateTime::currentMSecsSinceEpoch(); }, parent)
{
}

SnoozeBox::SnoozeBox(std::function<qint64()> clock, QObject *parent)
    : QObject(parent)
    , m_clock(std::move(clock))
{
    // Relógio de parede conferido de meio em meio minuto: vale mesmo se o PC dormir.
    m_ticker.setInterval(30'000);
    connect(&m_ticker, &QTimer::timeout, this, &SnoozeBox::onTick);
}

bool SnoozeBox::add(const QVariantMap &notification)
{
    if (m_items.size() >= kMax)
        return false;
    m_items.append({m_clock() + kDelayMs, notification});
    m_ticker.start();
    return true;
}

void SnoozeBox::removeByPhoneId(const QString &phoneId)
{
    if (phoneId.isEmpty())
        return;
    m_items.removeIf([&](const Item &i) { return i.notification.value(QStringLiteral("phoneId")).toString() == phoneId; });
}

void SnoozeBox::onTick()
{
    const qint64 now = m_clock();
    while (!m_items.isEmpty() && m_items.first().at <= now)
        emit due(m_items.takeFirst().notification);
    if (m_items.isEmpty())
        m_ticker.stop();
}

void SnoozeBox::supersede(const QVariantMap &notification)
{
    const QString id = notification.value(QStringLiteral("phoneId")).toString();
    if (id.isEmpty())
        return;
    m_items.removeIf([&](const Item &i) {
        const QVariantMap &old = i.notification;
        return old.value(QStringLiteral("phoneId")).toString() == id
            && (old.value(QStringLiteral("title")) != notification.value(QStringLiteral("title"))
                || old.value(QStringLiteral("body")) != notification.value(QStringLiteral("body")));
    });
}

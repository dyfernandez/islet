// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/notificationflow.h"

#include <algorithm>

NotificationFlow::NotificationFlow(QObject *parent, int gapMs)
    : QObject(parent)
    , m_waiting(this)
{
    m_showTimer.setSingleShot(true);
    m_nextTimer.setSingleShot(true);
    m_nextTimer.setInterval(gapMs);
    connect(&m_showTimer, &QTimer::timeout, this, &NotificationFlow::onShowTimeout);
    connect(&m_nextTimer, &QTimer::timeout, this, [this] {
        // O celular pode ter limpado a última enquanto a pílula encolhia.
        if (!m_waiting.isEmpty())
            show(m_waiting.takeFirstMap());
    });
}

QVariant NotificationFlow::current() const
{
    return m_notifying ? QVariant(m_current) : QVariant::fromValue(nullptr);
}

int NotificationFlow::showDurationMs(const QString &title, const QString &body)
{
    const int extra = std::min<qint64>(kExtraMaxMs, std::max<qint64>(0, qsizetype(title.size() + body.size()) - 60) * 40);
    return kBaseMs + extra;
}

void NotificationFlow::offer(const QVariantMap &n)
{
    if (!m_notifying)
        show(n);
    else
        m_waiting.enqueue(n);
}

void NotificationFlow::show(const QVariantMap &n)
{
    m_nextTimer.stop();
    m_current = n;
    m_notifying = true;
    m_showTimer.start(showDurationMs(n.value("title").toString(), n.value("body").toString()));
    emit currentChanged();
}

void NotificationFlow::showCall(const QVariantMap &call)
{
    m_nextTimer.stop();
    if (m_notifying)
        m_waiting.enqueue(m_current);
    m_current = call;
    m_notifying = true;
    m_showTimer.start(kCallRingingMs);
    emit currentChanged();
}

void NotificationFlow::replaceCurrent(const QVariantMap &n)
{
    if (!m_notifying)
        return;
    m_current = n;
    emit currentChanged();
}

void NotificationFlow::dismiss()
{
    m_showTimer.stop();
    if (m_notifying) {
        m_notifying = false;
        m_current.clear();
        emit currentChanged();
    }
    if (!m_waiting.isEmpty())
        m_nextTimer.start();
}

void NotificationFlow::endCall()
{
    if (m_notifying && m_current.value("kind").toString() == QLatin1String("call"))
        dismiss();
}

void NotificationFlow::removeByPhoneId(const QString &phoneId, bool dismissCurrent)
{
    m_waiting.removeByPhoneId(phoneId);
    if (dismissCurrent && m_notifying && m_current.value("phoneId").toString() == phoneId)
        dismiss();
}

void NotificationFlow::rearm(int ms)
{
    if (m_notifying)
        m_showTimer.start(ms);
}

void NotificationFlow::onShowTimeout()
{
    const bool isCall = m_current.value("kind").toString() == QLatin1String("call");
    if (m_replying || (m_hovering && !isCall))
        m_showTimer.start();   // continua lendo: conta de novo o mesmo tempo
    else
        dismiss();
}

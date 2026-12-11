// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/replysession.h"

#include "core/notification.h"

ReplySession::ReplySession(QObject *parent, int focusDelayMs, int idleMs, int sentMs)
    : QObject(parent)
{
    for (QTimer *timer : {&m_focusTimer, &m_idleTimer, &m_sentTimer})
        timer->setSingleShot(true);
    m_focusTimer.setInterval(focusDelayMs);
    m_idleTimer.setInterval(idleMs);
    m_sentTimer.setInterval(sentMs);

    connect(&m_focusTimer, &QTimer::timeout, this, [this] {
        emit focusRequested();
        m_idleTimer.start();
    });
    connect(&m_idleTimer, &QTimer::timeout, this, &ReplySession::close);
    connect(&m_sentTimer, &QTimer::timeout, this, &ReplySession::close);
}

void ReplySession::open(const QVariantMap &notification, bool windowHasFocus)
{
    if (m_sent) {
        m_sent = false;
        emit sentChanged();
    }
    m_hadFocus = windowHasFocus;
    m_target = notification;
    m_active = true;
    emit targetChanged();
    emit opened();
    m_focusTimer.start();
}

void ReplySession::close()
{
    if (!m_active)
        return;
    m_active = false;
    m_target.clear();
    m_focusTimer.stop();
    m_idleTimer.stop();
    m_sentTimer.stop();
    if (m_sent) {
        m_sent = false;
        emit sentChanged();
    }
    emit targetChanged();
    emit closed();
}

bool ReplySession::send(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || !m_active)
        return false;
    const Notification n = Notification::fromVariantMap(m_target);
    if (!n.hasReply)
        return false;
    m_idleTimer.stop();
    emit sendRequested(n.replyDevice, n.replyId, trimmed);
    m_sent = true;
    emit sentChanged();
    m_sentTimer.start();
    return true;
}

void ReplySession::touch()
{
    if (m_active && m_idleTimer.isActive())
        m_idleTimer.start();   // reinicia a contagem
}

void ReplySession::windowActiveChanged(bool windowActive)
{
    if (!m_active)
        return;
    if (windowActive)
        m_hadFocus = true;
    else if (m_hadFocus)
        close();
}

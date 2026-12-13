// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/donotdisturb.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantMap>

namespace {
QDBusMessage notifications(const QString &method)
{
    return QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.Notifications"),
                                          QStringLiteral("/org/freedesktop/Notifications"),
                                          QStringLiteral("org.freedesktop.Notifications"), method);
}
} // namespace

DoNotDisturb::DoNotDisturb(QObject *parent)
    : DoNotDisturb(Inhibit(), Release(), parent)
{
    m_inhibit = [this](std::function<void(uint)> done) {
        QDBusMessage call = notifications(QStringLiteral("Inhibit"));
        // O nome do .desktop é o que o Plasma mostra em "quem está bloqueando os avisos".
        call << QStringLiteral("org.islet.Islet") << QStringLiteral("Modo foco") << QVariantMap();
        auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [done](QDBusPendingCallWatcher *w) {
            w->deleteLater();
            const QDBusPendingReply<uint> reply = *w;
            if (reply.isError())
                qWarning("islet: não consegui ligar o Não Perturbe: %s", qPrintable(reply.error().message()));
            done(reply.isError() ? 0 : reply.value());
        });
    };
    m_release = [](uint cookie) {
        QDBusMessage call = notifications(QStringLiteral("UnInhibit"));
        call << cookie;
        QDBusConnection::sessionBus().asyncCall(call);
    };
}

DoNotDisturb::DoNotDisturb(Inhibit inhibit, Release release, QObject *parent)
    : QObject(parent)
    , m_inhibit(std::move(inhibit))
    , m_release(std::move(release))
{
}

void DoNotDisturb::setActive(bool active)
{
    m_wanted = active;
    if (active && !m_cookie && !m_pending) {
        m_pending = true;
        m_inhibit([this](uint cookie) {
            m_pending = false;
            m_cookie = cookie;
            if (!m_wanted)
                setActive(false);   // desistiram enquanto o Plasma respondia
        });
    } else if (!active && m_cookie) {
        m_release(m_cookie);
        m_cookie = 0;
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/doctorprobe.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QProcess>
#include <QtGlobal>

namespace {
// Resposta de uma linha de `systemctl --user <args>` (vazia se o systemctl não existe).
QString systemctl(const QStringList &args)
{
    QProcess p;
    p.start(QStringLiteral("systemctl"), QStringList{QStringLiteral("--user")} + args);
    if (!p.waitForFinished(3000))
        return {};
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}
}

DoctorFacts DoctorProbe::collect()
{
    DoctorFacts f;
    f.sessionType = qEnvironmentVariable("XDG_SESSION_TYPE");
    f.waylandDisplay = qEnvironmentVariable("WAYLAND_DISPLAY");
    f.desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");

    QDBusConnection bus = QDBusConnection::sessionBus();
    f.sessionBusConnected = bus.isConnected();
    if (f.sessionBusConnected) {
        QDBusConnectionInterface *iface = bus.interface();
        f.notificationServiceFound = iface->isServiceRegistered(QStringLiteral("org.freedesktop.Notifications"));
        f.isletRunning = iface->isServiceRegistered(QStringLiteral("org.islet.Islet"));
        f.kdeConnectRunning = iface->isServiceRegistered(QStringLiteral("org.kde.kdeconnect"));

        const QStringList names = iface->registeredServiceNames();
        for (const QString &name : names)
            if (name.startsWith(QLatin1String("org.mpris.MediaPlayer2.")))
                ++f.mediaPlayers;

        if (f.kdeConnectRunning) {
            // Só a quantidade de aparelhos pareados; nada do que há neles.
            QDBusInterface daemon(QStringLiteral("org.kde.kdeconnect"), QStringLiteral("/modules/kdeconnect"),
                                  QStringLiteral("org.kde.kdeconnect.daemon"), bus);
            const QDBusReply<QStringList> reply = daemon.call(QStringLiteral("devices"), false, true);
            if (reply.isValid())
                f.pairedDevices = reply.value().size();
        }
    }

    f.serviceState = systemctl({QStringLiteral("is-enabled"), QStringLiteral("islet.service")});
    if (f.serviceState.isEmpty() || f.serviceState.contains(QLatin1Char('\n')))
        f.serviceState = QStringLiteral("not-found");
    f.serviceActive = systemctl({QStringLiteral("is-active"), QStringLiteral("islet.service")}) == QLatin1String("active");
    return f;
}

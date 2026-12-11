// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/doctorreport.h"

std::vector<DoctorCheck> DoctorReport::build(const DoctorFacts &f)
{
    std::vector<DoctorCheck> out;
    auto add = [&out](DoctorCheck::Level level, const QString &title, const QString &hint = QString()) {
        out.push_back({level, title, hint});
    };

    // Sem Wayland não há ilha: o layer-shell só existe nele.
    if (f.sessionType == QLatin1String("wayland") && !f.waylandDisplay.isEmpty())
        add(DoctorCheck::Ok, QStringLiteral("Wayland session"));
    else
        add(DoctorCheck::Failure, QStringLiteral("Not a Wayland session (found: %1)").arg(f.sessionType.isEmpty() ? QStringLiteral("unknown") : f.sessionType),
            QStringLiteral("Islet only works on Wayland. At the login screen, choose \"Plasma (Wayland)\"."));

    if (f.desktop.contains(QLatin1String("KDE"), Qt::CaseInsensitive))
        add(DoctorCheck::Ok, QStringLiteral("KDE Plasma desktop"));
    else
        add(DoctorCheck::Warning, QStringLiteral("Desktop is \"%1\", not KDE Plasma").arg(f.desktop.isEmpty() ? QStringLiteral("unknown") : f.desktop),
            QStringLiteral("Islet is made for KDE Plasma 6; elsewhere the island may not sit at the top of the screen."));

    if (!f.sessionBusConnected) {
        add(DoctorCheck::Failure, QStringLiteral("Cannot reach the session D-Bus"),
            QStringLiteral("Run Islet from your graphical session (not from a bare terminal over ssh)."));
    } else {
        add(DoctorCheck::Ok, QStringLiteral("Session D-Bus"));
        if (f.notificationServiceFound)
            add(DoctorCheck::Ok, QStringLiteral("Notification service found"));
        else
            add(DoctorCheck::Warning, QStringLiteral("No notification service on the session bus"),
                QStringLiteral("Desktop notifications will not show. Plasma provides this service when it is running."));
    }

    if (!f.kdeConnectRunning)
        add(DoctorCheck::Warning, QStringLiteral("KDE Connect is not running (optional)"),
            QStringLiteral("Install and start KDE Connect to see phone notifications, calls and battery."));
    else if (f.pairedDevices == 0)
        add(DoctorCheck::Warning, QStringLiteral("KDE Connect is running, but no phone is paired"),
            QStringLiteral("Pair your phone in KDE Connect (System Settings) to see its notifications."));
    else if (f.pairedDevices > 0)
        add(DoctorCheck::Ok, QStringLiteral("KDE Connect: %1 paired device(s)").arg(f.pairedDevices));
    else
        add(DoctorCheck::Ok, QStringLiteral("KDE Connect is running"));

    add(DoctorCheck::Ok, QStringLiteral("Media players found: %1").arg(f.mediaPlayers));

    if (f.serviceState == QLatin1String("enabled")) {
        add(DoctorCheck::Ok, QStringLiteral("Starts with the session (systemd user service enabled)"));
    } else if (f.serviceState == QLatin1String("not-found")) {
        add(DoctorCheck::Warning, QStringLiteral("systemd user service not installed"),
            QStringLiteral("Install Islet with its package or run \"cmake --install build\" to get islet.service."));
    } else {
        add(DoctorCheck::Warning, QStringLiteral("Does not start with the session (service is %1)").arg(f.serviceState.isEmpty() ? QStringLiteral("unknown") : f.serviceState),
            QStringLiteral("Run: systemctl --user enable --now islet   (or use the switch in the settings)"));
    }

    if (f.isletRunning)
        add(DoctorCheck::Ok, QStringLiteral("Islet is running in this session"));
    else
        add(DoctorCheck::Warning, QStringLiteral("Islet is not running"),
            QStringLiteral("Start it with: systemctl --user start islet   (or just run: islet)"));
    return out;
}

QString DoctorReport::render(const std::vector<DoctorCheck> &checks)
{
    QString text;
    for (const DoctorCheck &c : checks) {
        const QString mark = c.level == DoctorCheck::Ok ? QStringLiteral("✔")
                           : c.level == DoctorCheck::Warning ? QStringLiteral("!") : QStringLiteral("✘");
        text += mark + QLatin1Char(' ') + c.title + QLatin1Char('\n');
        if (!c.hint.isEmpty())
            text += QStringLiteral("    ") + c.hint + QLatin1Char('\n');
    }
    return text;
}

bool DoctorReport::hasFailure(const std::vector<DoctorCheck> &checks)
{
    for (const DoctorCheck &c : checks)
        if (c.level == DoctorCheck::Failure)
            return true;
    return false;
}

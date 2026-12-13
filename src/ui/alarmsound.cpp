// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/alarmsound.h"

#include <QProcess>

void islet::playAlarm()
{
    // O som do tema de sons do KDE; se o canberra não existir, o arquivo do freedesktop.
    if (QProcess::startDetached(QStringLiteral("canberra-gtk-play"),
                                {QStringLiteral("-i"), QStringLiteral("alarm-clock-elapsed"),
                                 QStringLiteral("-d"), QStringLiteral("Islet timer")}))
        return;
    QProcess::startDetached(QStringLiteral("paplay"),
                            {QStringLiteral("/usr/share/sounds/freedesktop/stereo/alarm-clock-elapsed.oga")});
}

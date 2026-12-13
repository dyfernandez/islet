// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/notificationgate.h"

bool NotificationGate::opensIsland(const QString &kind, bool silent, bool vip, bool focusing) const
{
    if (vip)
        return true;
    // A bateria não passa pelo Não Perturbe do sistema, então o foco precisa segurá-la aqui.
    if (focusing && kind == QLatin1String("battery"))
        return false;
    return !silent;
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/phonebattery.h"

bool PhoneBattery::update(int charge, bool charging)
{
    const bool known = m_charge >= 0;
    m_charge = charge;
    m_charging = charging;
    emit changed();

    if (charging || charge > 30) {   // recarregou: rearma os avisos
        m_warnedStep = 0;
        return false;
    }
    const int step = charge <= 10 ? 2 : charge <= 20 ? 1 : 0;
    if (step <= m_warnedStep)
        return false;
    m_warnedStep = step;
    return known;
}

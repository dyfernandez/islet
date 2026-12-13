// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/volumescroll.h"

#include <algorithm>

double VolumeScroll::apply(double volume, int angleDelta)
{
    if (volume < 0)
        return volume;
    if ((angleDelta > 0 && m_left < 0) || (angleDelta < 0 && m_left > 0))
        m_left = 0;   // mudou de sentido: a sobra antiga não vale
    m_left += angleDelta;
    const int steps = m_left / kNotch;
    m_left -= steps * kNotch;
    return std::clamp(volume + steps * kStep, 0.0, 1.0);
}

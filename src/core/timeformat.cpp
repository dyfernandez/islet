// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/timeformat.h"

#include <QStringList>

#include <cmath>

namespace {
QString two(qint64 n)
{
    return (n < 10 ? QStringLiteral("0") : QString()) + QString::number(n);
}
}

QString TimeFormat::remaining(qint64 ms)
{
    const qint64 total = qint64(std::ceil(double(ms) / 1000.0));
    const qint64 h = total / 3600;
    const qint64 m = (total % 3600) / 60;
    const qint64 sec = total % 60;
    return h > 0 ? QString::number(h) + QLatin1Char(':') + two(m) + QLatin1Char(':') + two(sec)
                 : QString::number(m) + QLatin1Char(':') + two(sec);
}

QString TimeFormat::duration(qint64 ms)
{
    const qint64 total = qint64(std::floor(double(ms) / 1000.0 + 0.5));   // arredonda como o Math.round
    const qint64 h = total / 3600;
    const qint64 m = (total % 3600) / 60;
    const qint64 sec = total % 60;
    QStringList parts;
    if (h)
        parts << QString::number(h) + QStringLiteral(" h");
    if (m)
        parts << QString::number(m) + QStringLiteral(" min");
    if (sec)
        parts << QString::number(sec) + QStringLiteral(" s");
    return parts.join(QLatin1Char(' '));
}

QString TimeFormat::clock(int totalSeconds)
{
    return QString::number(totalSeconds / 60) + QLatin1Char(':') + two(totalSeconds % 60);
}

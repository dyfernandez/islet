// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/calltracker.h"

#include <QVariantMap>

namespace {
bool unknown(const QString &text)
{
    return text.isEmpty() || text.compare(QLatin1String("unknown number"), Qt::CaseInsensitive) == 0;
}
}

CallTracker::Call CallTracker::interpret(const QString &event, const QString &number, const QString &name)
{
    Call call;
    if (event == QLatin1String("callReceived"))
        call.kind = Ringing;
    else if (event == QLatin1String("missedCall"))
        call.kind = Missed;
    else
        call.kind = Ended;

    call.who = !unknown(name) ? name : !unknown(number) ? number : QStringLiteral("Número desconhecido");
    if (!unknown(name) && !unknown(number) && name != number)
        call.detail = number;
    return call;
}

QVariantMap CallTracker::describe(const QString &event, const QString &number, const QString &name) const
{
    const Call call = interpret(event, number, name);
    return {{QStringLiteral("kind"), int(call.kind)},
            {QStringLiteral("who"), call.who},
            {QStringLiteral("detail"), call.detail}};
}

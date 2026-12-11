// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/notification.h"

#include <QMetaType>

int Notification::priority() const
{
    if (kind == QLatin1String("call"))
        return 5;
    if (hasReply || kind == QLatin1String("missed"))
        return 4;
    if (kind == QLatin1String("battery") || critical)
        return 3;
    return 2;
}

Notification Notification::fromVariantMap(const QVariantMap &map)
{
    Notification n;
    n.app = map.value(QStringLiteral("app")).toString();
    n.icon = map.value(QStringLiteral("icon")).toString();
    n.title = map.value(QStringLiteral("title")).toString();
    n.body = map.value(QStringLiteral("body")).toString();
    n.kind = map.value(QStringLiteral("kind")).toString();
    n.critical = map.value(QStringLiteral("critical")).toBool();
    n.phoneId = map.value(QStringLiteral("phoneId")).toString();
    n.time = map.value(QStringLiteral("time")).toLongLong();
    n.level = map.value(QStringLiteral("level"), -1).toInt();
    // `reply` é { device, id } quando dá para responder; null ou ausente quando não dá.
    const QVariant reply = map.value(QStringLiteral("reply"));
    if (reply.typeId() == QMetaType::QVariantMap) {
        const QVariantMap r = reply.toMap();
        n.hasReply = !r.isEmpty();
        n.replyDevice = r.value(QStringLiteral("device")).toString();
        n.replyId = r.value(QStringLiteral("id")).toString();
    }
    return n;
}

QVariantMap Notification::toVariantMap() const
{
    QVariantMap map{
        {QStringLiteral("app"), app},
        {QStringLiteral("icon"), icon},
        {QStringLiteral("title"), title},
        {QStringLiteral("body"), body},
        {QStringLiteral("kind"), kind},
        {QStringLiteral("critical"), critical},
        {QStringLiteral("phoneId"), phoneId},
        {QStringLiteral("time"), time},
        {QStringLiteral("level"), level},
    };
    if (hasReply)
        map.insert(QStringLiteral("reply"), QVariantMap{{QStringLiteral("device"), replyDevice},
                                                        {QStringLiteral("id"), replyId}});
    else
        map.insert(QStringLiteral("reply"), QVariant::fromValue(nullptr));   // vira null no JavaScript
    return map;
}

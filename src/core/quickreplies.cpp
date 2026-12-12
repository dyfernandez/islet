// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/quickreplies.h"

QStringList QuickReplies::defaults()
{
    return {QStringLiteral("Já te respondo"), QStringLiteral("👍"), QStringLiteral("Falo depois")};
}

QStringList QuickReplies::normalize(const QStringList &items)
{
    QStringList result;
    for (const QString &item : items) {
        QString text = item.trimmed();
        if (text.size() > kMaxLength)
            text = text.left(kMaxLength).trimmed();
        if (text.isEmpty())
            continue;
        bool repeated = false;
        for (const QString &seen : std::as_const(result))
            repeated = repeated || seen.compare(text, Qt::CaseInsensitive) == 0;
        if (repeated)
            continue;
        result << text;
        if (result.size() == kMaxCount)
            break;
    }
    return result;
}

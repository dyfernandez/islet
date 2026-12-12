// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/linkextractor.h"

#include <QRegularExpression>
#include <QUrl>

namespace {
// Pontuação que costuma vir colada depois do link, na frase.
bool isTrailingPunctuation(QChar c)
{
    return QStringLiteral(".,;:!?'\"»…").contains(c);
}

// ")" no fim só faz parte do link se ele abriu um "(" ("…/Foo_(bar)").
QString stripTrailing(QString link)
{
    while (!link.isEmpty()) {
        const QChar last = link.back();
        if (isTrailingPunctuation(last)) {
            link.chop(1);
        } else if (QStringLiteral(")]}>").contains(last)) {
            const QChar open = last == QLatin1Char(')') ? QLatin1Char('(')
                              : last == QLatin1Char(']') ? QLatin1Char('[')
                              : last == QLatin1Char('}') ? QLatin1Char('{') : QLatin1Char('<');
            if (link.count(open) >= link.count(last))
                break;
            link.chop(1);
        } else {
            break;
        }
    }
    return link;
}
} // namespace

QString LinkExtractor::find(const QString &text)
{
    static const QRegularExpression candidate(QStringLiteral(R"((?:https?://|www\.)[^\s<>"]+)"),
                                              QRegularExpression::CaseInsensitiveOption);
    auto it = candidate.globalMatch(text);
    while (it.hasNext()) {
        QString link = stripTrailing(it.next().captured(0));
        if (link.startsWith(QLatin1String("www."), Qt::CaseInsensitive))
            link.prepend(QStringLiteral("https://"));

        const QUrl url(link, QUrl::StrictMode);
        const QString scheme = url.scheme().toLower();
        if (!url.isValid() || (scheme != QLatin1String("http") && scheme != QLatin1String("https")))
            continue;
        // Sem usuário embutido (esconde o destino) e com domínio de verdade.
        if (!url.userInfo().isEmpty() || !url.host().contains(QLatin1Char('.')))
            continue;
        return link;
    }
    return {};
}

QString LinkExtractor::host(const QString &url)
{
    return QUrl(url).host(QUrl::EncodeUnicode);
}

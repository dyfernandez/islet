// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/phonenumber.h"

#include <QRegularExpression>
#include <QUrl>

QString PhoneNumber::searchUrl(const QString &text)
{
    // "+" só no começo; no resto, dígitos e os separadores comuns de telefone.
    static const QRegularExpression shape(QStringLiteral(R"(^\+?[\d\s().-]+$)"));
    const QString trimmed = text.trimmed();
    if (!shape.match(trimmed).hasMatch())
        return {};

    QString normalized;
    int digits = 0;
    for (const QChar c : trimmed) {
        if (c.isDigit()) {
            normalized += c;
            ++digits;
        }
    }
    if (digits < 8 || digits > 15)
        return {};
    if (trimmed.startsWith(QLatin1Char('+')))
        normalized.prepend(QLatin1Char('+'));

    // DuckDuckGo: não guarda a busca ligada a um perfil.
    return QStringLiteral("https://duckduckgo.com/?q=")
           + QString::fromLatin1(QUrl::toPercentEncoding(normalized));
}

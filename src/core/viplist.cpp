// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/viplist.h"

#include <QRegularExpression>

namespace {
// Sem acentos e sem caixa: "João" e "joao" são a mesma pessoa.
QString fold(const QString &text)
{
    QString out;
    for (const QChar c : text.normalized(QString::NormalizationForm_D)) {
        if (!c.isMark())
            out += c;
    }
    return out.toCaseFolded();
}

// Palavra inteira: "Ana" não casa "Mariana".
bool hasName(const QString &text, const QString &name)
{
    const QRegularExpression whole(QStringLiteral("(?<![\\p{L}\\p{N}])") + QRegularExpression::escape(name)
                                       + QStringLiteral("(?![\\p{L}\\p{N}])"),
                                   QRegularExpression::UseUnicodePropertiesOption);
    return whole.match(text).hasMatch();
}
} // namespace

bool VipList::matches(const QStringList &names, const QString &title, const QString &body)
{
    // No grupo o título é o nome do grupo; quem mandou vem antes do primeiro ":" do corpo.
    const qsizetype colon = body.indexOf(QLatin1Char(':'));
    const QString heading = fold(title);
    const QString sender = colon > 0 ? fold(body.left(colon)) : QString();
    for (const QString &item : names) {
        const QString name = fold(item.trimmed());
        if (!name.isEmpty() && (hasName(heading, name) || hasName(sender, name)))
            return true;
    }
    return false;
}

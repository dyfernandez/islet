// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/verificationcode.h"

#include <QRegularExpression>

namespace {
using Opt = QRegularExpression::PatternOption;

// Palavras que dizem "isto é um código": sem uma delas, qualquer número de 4 a 8 dígitos
// (pedido, valor, endereço) viraria um falso "Copiar".
const QRegularExpression &keyword()
{
    static const QRegularExpression re(
        QStringLiteral(R"(c[óo]d|code|verifica|otp\b|senha|token|\bpin\b|passcode|confirma|autentica)"
                       R"(|one-time|single-use|segur|security|acesso|log-?in|sign-?in)"),
        QRegularExpression::PatternOptions(Opt::CaseInsensitiveOption | Opt::UseUnicodePropertiesOption));
    return re;
}

// O que parece dinheiro ou telefone sai do texto antes de procurar o código.
QString withoutNoise(QString text)
{
    static const QRegularExpression money(QStringLiteral(R"((?:R\$|US\$|\$|€|£)\s*[\d.,]+)"));
    static const QRegularExpression phone(QStringLiteral(R"(\+?\d(?:[\s().-]?\d){8,})"));   // 9 dígitos ou mais
    text.replace(money, QStringLiteral(" "));
    text.replace(phone, QStringLiteral(" "));
    return text;
}

bool looksLikeYear(const QString &digits)
{
    if (digits.size() != 4)
        return false;
    const int n = digits.toInt();
    return n >= 1900 && n <= 2099;
}

// O formato padronizado (WICG "origin-bound one-time codes"): a última linha é "@site.com #CÓDIGO".
// É um sinal explícito, então vale sem palavra-chave e o código pode ter letras.
QString originBoundCode(const QString &text)
{
    static const QRegularExpression lastLine(QStringLiteral(R"(^@\S+ #(\S+))"));
    const QStringList lines = text.split(QLatin1Char('\n'));
    for (auto it = lines.crbegin(); it != lines.crend(); ++it) {
        const QString line = it->trimmed();
        if (line.isEmpty())
            continue;
        const auto match = lastLine.match(line);
        return match.hasMatch() ? match.captured(1) : QString();
    }
    return {};
}

// Código com letras e números ("AB12CD", "X7K9-2MQP"), só logo depois de "código é" / "code is",
// ou logo antes de "is your ... code": letras soltas num texto qualquer são palavras.
QString mixedCode(const QString &text)
{
    static const QRegularExpression after(
        QStringLiteral(R"((?:c[óo]d\w*|code|senha|password|pin|token)\b[^\n.:]{0,40}?(?:\bis\b|\bé\b|:)\s*([A-Za-z0-9][A-Za-z0-9-]{3,11})\b)"),
        QRegularExpression::PatternOptions(Opt::CaseInsensitiveOption | Opt::UseUnicodePropertiesOption));
    static const QRegularExpression before(
        QStringLiteral(R"(\b([A-Za-z0-9][A-Za-z0-9-]{3,11})\s+is\s+your\b[^\n.]{0,40}\bcode)"),
        QRegularExpression::PatternOptions(Opt::CaseInsensitiveOption));
    for (const QRegularExpression *re : {&after, &before}) {
        auto it = re->globalMatch(text);
        while (it.hasNext()) {
            const QString token = it.next().captured(1);
            QString plain = token;
            plain.remove(QLatin1Char('-'));
            bool letter = false;
            bool digit = false;
            for (const QChar c : plain) {
                letter = letter || c.isLetter();
                digit = digit || c.isDigit();
            }
            if (letter && digit && plain.size() >= 5)   // palavra comum não tem número
                return token;
        }
    }
    return {};
}
} // namespace

QString VerificationCode::find(const QString &text)
{
    if (const QString bound = originBoundCode(text); !bound.isEmpty())
        return bound;
    if (!text.contains(keyword()))
        return {};

    // 4 a 8 dígitos seguidos, ou em dois grupos ("123 456", "123-456"); não colados em letras,
    // em outros dígitos, em decimais ("12,50"), em horas ("18:40") nem em porcentagem.
    static const QRegularExpression candidate(
        QStringLiteral(R"((?<![\w.,:$])(\d{3}[- ]\d{3,4}|\d{4,8})(?![\w])(?![.,:%]\d)(?!\s?%))"));

    QString year;
    auto it = candidate.globalMatch(withoutNoise(text));
    while (it.hasNext()) {
        QString digits = it.next().captured(1);
        digits.remove(QLatin1Char(' ')).remove(QLatin1Char('-'));
        if (looksLikeYear(digits)) {
            if (year.isEmpty())
                year = digits;
            continue;
        }
        return digits;
    }
    if (const QString mixed = mixedCode(text); !mixed.isEmpty())
        return mixed;
    return year;   // só um ano? então talvez seja mesmo o código
}

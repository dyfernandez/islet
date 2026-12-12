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
} // namespace

QString VerificationCode::find(const QString &text)
{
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
    return year;   // só um ano? então talvez seja mesmo o código
}

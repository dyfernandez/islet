// SPDX-License-Identifier: GPL-3.0-or-later
//
// Diz se um aviso é de uma das pessoas importantes: o nome como palavra inteira no título, ou
// como remetente no começo do corpo (mensagem de grupo).
#pragma once

#include <QStringList>

class VipList
{
public:
    static bool matches(const QStringList &names, const QString &title, const QString &body);
};

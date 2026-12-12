// SPDX-License-Identifier: GPL-3.0-or-later
//
// As respostas prontas ("Já te respondo", "👍"): quais vêm de fábrica e como uma lista digitada
// pelo usuário é limpa antes de virar botões na tela de resposta.
#pragma once

#include <QStringList>

class QuickReplies
{
public:
    static constexpr int kMaxCount = 4;      // cabem em uma fileira sem apertar o texto
    static constexpr int kMaxLength = 60;    // o resto é cortado

    // O que vale enquanto o usuário não mexeu na lista.
    static QStringList defaults();

    // Tira espaços das pontas, descarta vazios e repetidos (sem ligar para maiúsculas),
    // corta cada texto em kMaxLength e fica com as primeiras kMaxCount.
    static QStringList normalize(const QStringList &items);
};

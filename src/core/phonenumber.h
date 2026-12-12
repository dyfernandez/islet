// SPDX-License-Identifier: GPL-3.0-or-later
//
// Decide se o título de uma chamada é um número de telefone que dá para pesquisar e monta o
// endereço da busca. Não consulta a rede: só entrega o endereço, que abre quando o usuário clica.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class PhoneNumber : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // O endereço da busca para `text`, ou "" se o texto não é só um telefone. Chamada de quem
    // não está nos contatos mostra o número no lugar do nome, então número no título = contato
    // desconhecido; nome de contato, "Número desconhecido" (número oculto) e texto comum não
    // têm botão. Vale de 8 a 15 dígitos (o máximo do padrão internacional), com +, espaço,
    // parênteses, hífen e ponto; qualquer letra desqualifica.
    Q_INVOKABLE static QString searchUrl(const QString &text);
};

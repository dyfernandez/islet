// SPDX-License-Identifier: GPL-3.0-or-later
//
// Acha o primeiro link da web no texto de um aviso, para a ilha oferecer "Abrir". Só olha o
// texto que já chegou; não abre nada nem consulta a rede.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class LinkExtractor : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // O primeiro endereço http(s) do texto (ou "www.", que vira https), sem pontuação colada no
    // fim ("veja https://a.com/x." -> "https://a.com/x"), ou "" se não há. Só vale com endereço
    // de site de verdade: nome com ponto e sem usuário embutido ("https://banco.com@golpe.com"
    // não passa). Outros esquemas (file:, javascript:, ftp:...) nunca são aceitos.
    Q_INVOKABLE static QString find(const QString &text);

    // O domínio que o navegador vai abrir, para mostrar no botão antes do clique. Domínios com
    // letras fora do alfabeto latino aparecem na forma "xn--...", que denuncia sósias.
    Q_INVOKABLE static QString host(const QString &url);
};

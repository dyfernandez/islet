// SPDX-License-Identifier: GPL-3.0-or-later
//
// Abre um link no navegador padrão quando o usuário clica em "Abrir" no cartão. Só abre endereço
// http ou https, e só quando o QML pede: a ilha nunca abre nada sozinha.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class LinkOpener : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // false (e nada acontece) se o endereço não for http(s).
    Q_INVOKABLE static bool open(const QString &url);
};

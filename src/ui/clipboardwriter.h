// SPDX-License-Identifier: GPL-3.0-or-later
//
// Deixa o QML copiar um texto para a área de transferência (o botão "Copiar" do cartão).
// Só escreve: a ilha nunca lê o que o usuário copiou.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class ClipboardWriter : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Clipboard)
    QML_SINGLETON

public:
    Q_INVOKABLE static void copy(const QString &text);
};

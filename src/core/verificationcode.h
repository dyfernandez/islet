// SPDX-License-Identifier: GPL-3.0-or-later
//
// Acha o código de verificação (SMS, e-mail, app de banco) no texto de um aviso, para a ilha
// oferecer "Copiar". Só olha o texto que já chegou; não guarda nada.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class VerificationCode : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // O código, só com os dígitos ("482 913" -> "482913"), ou "" se o texto não parece ter um.
    // Só vale se o texto fala de código, senha, verificação etc. e traz de 4 a 8 dígitos.
    // Preço, telefone, hora, porcentagem e decimais não contam; ano (2026) só se não houver outro.
    // Códigos com letras ("AB12CD") valem em dois casos: a última linha no formato padronizado
    // "@site.com #CÓDIGO" (sem precisar de palavra-chave) e um token com letra e número logo
    // depois de "código é" ou antes de "is your ... code".
    Q_INVOKABLE static QString find(const QString &text);
};

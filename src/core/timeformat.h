// SPDX-License-Identifier: GPL-3.0-or-later
//
// Como a ilha escreve tempo: o que falta do timer, a duração de um timer e a posição da faixa.
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class TimeFormat : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // O que falta, arredondado para cima: 90500 -> "1:31"; 3661000 -> "1:01:01".
    Q_INVOKABLE static QString remaining(qint64 ms);
    // A duração por extenso: 300000 -> "5 min"; 90000 -> "1 min 30 s"; 5400000 -> "1 h 30 min".
    Q_INVOKABLE static QString duration(qint64 ms);
    // Posição da faixa: 83 -> "1:23".
    Q_INVOKABLE static QString clock(int totalSeconds);
};

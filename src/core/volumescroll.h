// SPDX-License-Identifier: GPL-3.0-or-later
//
// Transforma a rolagem sobre a ilha em passos de 5% de volume, guardando a sobra: o touchpad
// manda muitos valores pequenos, a roda do mouse manda 120 de cada vez.
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class VolumeScroll : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    static constexpr int kNotch = 120;       // um clique da roda
    static constexpr double kStep = 0.05;

    using QObject::QObject;

    // Volume novo (0 a 1). Volume negativo (player sem controle) volta como veio.
    Q_INVOKABLE double apply(double volume, int angleDelta);

private:
    int m_left = 0;
};

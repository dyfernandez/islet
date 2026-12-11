// SPDX-License-Identifier: GPL-3.0-or-later
//
// A bateria do celular: guarda o nível e decide quando vale avisar "bateria baixa".
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class PhoneBattery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int charge READ charge NOTIFY changed)         // 0 a 100; -1 = ainda não sei
    Q_PROPERTY(bool charging READ charging NOTIFY changed)    // ligado no carregador

public:
    explicit PhoneBattery(QObject *parent = nullptr) : QObject(parent) {}

    int charge() const { return m_charge; }
    bool charging() const { return m_charging; }

    // Chega uma leitura nova. Devolve true se é hora de avisar "bateria baixa": cai a 20% e
    // depois a 10% (um aviso para cada), e só volta a avisar depois de passar de 30% ou de
    // ligar no carregador. A primeira leitura nunca avisa: só anota o nível, porque a queda
    // aconteceu antes de a ilha estar rodando.
    Q_INVOKABLE bool update(int charge, bool charging);

signals:
    void changed();

private:
    int m_charge = -1;
    bool m_charging = false;
    int m_warnedStep = 0;   // 0 nada avisado, 1 avisou 20%, 2 avisou 10%
};

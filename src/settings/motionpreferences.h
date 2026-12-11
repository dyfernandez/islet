// SPDX-License-Identifier: GPL-3.0-or-later
//
// Quanto movimento a interface deve ter: a velocidade das animações do Plasma e a
// escolha de "reduzir movimento" do usuário.
#pragma once

#include <QObject>
#include <QString>
#include <QVariant>

#include <optional>

class Config;

class MotionPreferences : public QObject
{
    Q_OBJECT
    // Velocidade das animações do Plasma (Configurações do Sistema > Animações; 0 = sem animação).
    Q_PROPERTY(qreal scale READ scale CONSTANT)
    // Movimento reduzido: o Plasma sem animações, ou [Motion] Reduce=true no islet.conf.
    Q_PROPERTY(bool reduce READ reduce NOTIFY changed)

public:
    explicit MotionPreferences(Config *config, QObject *parent = nullptr);

    qreal scale() const { return m_scale; }
    bool reduce() const { return m_reduce; }

    // A escala a partir do que o Plasma grava em kdeglobals ([KDE] AnimationDurationFactor;
    // vazio ou ilegível = 1) e da variável ISLET_MOTION_SCALE, que só serve para desenvolver
    // (8 = animações 8 vezes mais lentas) e vence o Plasma quando é um número.
    static qreal scaleFrom(const QVariant &kdeFactor, const std::optional<QString> &devOverride);
    // Quanto dura uma animação de `ms` no ritmo atual: 0 se o Plasma não anima; um fade
    // curto (120 ms) com movimento reduzido; senão `ms` na velocidade do Plasma.
    Q_INVOKABLE int duration(int ms) const { return durationFor(ms, m_scale, m_reduce); }
    static int durationFor(int ms, qreal scale, bool reduce);
    // Reduz se o Plasma está sem animações ou se o usuário pediu.
    static bool effectiveReduce(qreal scale, bool userSetting);

signals:
    void changed();

private:
    void recompute();

    Config *m_config;
    qreal m_scale = 1.0;
    bool m_reduce = false;
};

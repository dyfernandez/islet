// SPDX-License-Identifier: GPL-3.0-or-later
//
// Liga e desliga o Não Perturbe do Plasma, desfazendo só a inibição que a própria ilha pediu.
// Se a ilha morrer, o Plasma solta a inibição sozinho.
#pragma once

#include <QObject>

#include <functional>

class DoNotDisturb : public QObject
{
    Q_OBJECT

public:
    using Inhibit = std::function<void(std::function<void(uint)>)>;   // pede; devolve o cookie depois
    using Release = std::function<void(uint)>;

    explicit DoNotDisturb(QObject *parent = nullptr);                 // pelo D-Bus
    DoNotDisturb(Inhibit inhibit, Release release, QObject *parent = nullptr);

    void setActive(bool active);

private:
    Inhibit m_inhibit;
    Release m_release;
    bool m_wanted = false;
    bool m_pending = false;   // pedido feito, resposta ainda não chegou
    uint m_cookie = 0;        // 0 = sem inibição nossa
};

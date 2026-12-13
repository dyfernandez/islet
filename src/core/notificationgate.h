// SPDX-License-Identifier: GPL-3.0-or-later
//
// Decide se um aviso abre a ilha ou só vai para o histórico (Não Perturbe, VIP e foco).
#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class NotificationGate : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // `kind` é o do aviso ("", "missed", "battery"); `silent` é o Não Perturbe; `focusing`, o foco.
    Q_INVOKABLE bool opensIsland(const QString &kind, bool silent, bool vip, bool focusing) const;
};

// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa quando um aviso abre a ilha: Não Perturbe, VIP e foco.
#include <QtTest>

#include "core/notificationgate.h"

class TestNotificationGate : public QObject
{
    Q_OBJECT

private slots:
    void opensIsland();
};

void TestNotificationGate::opensIsland()
{
    NotificationGate gate;
    //                        tipo        silencioso VIP    foco
    QVERIFY(gate.opensIsland("", false, false, false));
    QVERIFY(gate.opensIsland("", true, true, true));            // VIP fura tudo
    QVERIFY(!gate.opensIsland("", true, false, false));         // Não Perturbe
    QVERIFY(!gate.opensIsland("battery", false, false, true));  // bateria espera o foco acabar
    QVERIFY(gate.opensIsland("battery", false, false, false));
    QVERIFY(gate.opensIsland("missed", false, false, true));    // chamada passa
}

QTEST_MAIN(TestNotificationGate)
#include "tst_notificationgate.moc"

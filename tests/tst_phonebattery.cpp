// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa quando a ilha avisa "bateria baixa" do celular.
#include <QtTest>

#include "core/phonebattery.h"

class TestPhoneBattery : public QObject
{
    Q_OBJECT

private slots:
    void firstReadingNeverWarns();
    void warnsAt20ThenAt10();
    void oneWarningPerLevel();
    void doesNotWarnAbove20();
    void chargingNeverWarnsAndRearms();
    void rearmsAbove30();
    void between21And30DoesNotRearm();
    void keepsLevel();
};

void TestPhoneBattery::firstReadingNeverWarns()
{
    PhoneBattery battery;
    QCOMPARE(battery.charge(), -1);
    QVERIFY(!battery.update(8, false));   // a queda foi antes de a ilha rodar: só anota
    QCOMPARE(battery.charge(), 8);
}

void TestPhoneBattery::warnsAt20ThenAt10()
{
    PhoneBattery battery;
    battery.update(50, false);
    QVERIFY(!battery.update(25, false));
    QVERIFY(battery.update(20, false));    // 20%: primeiro aviso
    QVERIFY(battery.update(10, false));    // 10%: segundo aviso
}

void TestPhoneBattery::oneWarningPerLevel()
{
    PhoneBattery battery;
    battery.update(50, false);
    QVERIFY(battery.update(19, false));
    QVERIFY(!battery.update(18, false));   // mesmo nível: não repete
    QVERIFY(!battery.update(11, false));
    QVERIFY(battery.update(10, false));
    QVERIFY(!battery.update(5, false));    // já avisou os dois
}

void TestPhoneBattery::doesNotWarnAbove20()
{
    PhoneBattery battery;
    battery.update(90, false);
    QVERIFY(!battery.update(21, false));
    QVERIFY(!battery.update(30, false));
}

void TestPhoneBattery::chargingNeverWarnsAndRearms()
{
    PhoneBattery battery;
    battery.update(50, false);
    QVERIFY(battery.update(15, false));
    QVERIFY(!battery.update(9, true));     // carregando: nunca avisa
    QVERIFY(battery.update(9, false));     // desligou o carregador: o aviso de 10% volta
}

void TestPhoneBattery::rearmsAbove30()
{
    PhoneBattery battery;
    battery.update(50, false);
    QVERIFY(battery.update(15, false));
    QVERIFY(!battery.update(40, false));   // recarregou
    QVERIFY(battery.update(15, false));    // caiu de novo: avisa de novo
}

void TestPhoneBattery::between21And30DoesNotRearm()
{
    PhoneBattery battery;
    battery.update(50, false);
    QVERIFY(battery.update(15, false));
    QVERIFY(!battery.update(25, false));   // subiu um pouco, mas não passou de 30%
    QVERIFY(!battery.update(15, false));   // então não avisa de novo
}

void TestPhoneBattery::keepsLevel()
{
    PhoneBattery battery;
    QSignalSpy spy(&battery, &PhoneBattery::changed);
    battery.update(77, true);
    QCOMPARE(battery.charge(), 77);
    QVERIFY(battery.charging());
    QCOMPARE(spy.count(), 1);
}

QTEST_MAIN(TestPhoneBattery)
#include "tst_phonebattery.moc"

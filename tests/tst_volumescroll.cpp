// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a rolagem virando passos de volume, com a roda do mouse e com o touchpad.
#include <QtTest>

#include "core/volumescroll.h"

class TestVolumeScroll : public QObject
{
    Q_OBJECT

private slots:
    void wheelSteps();
    void touchpadAccumulates();
    void limitsAndNoVolume();
    void reversingDropsLeftover();
};

void TestVolumeScroll::wheelSteps()
{
    VolumeScroll s;
    QCOMPARE(s.apply(0.5, 120), 0.55);
    QCOMPARE(s.apply(0.5, -120), 0.45);
}

void TestVolumeScroll::touchpadAccumulates()
{
    VolumeScroll s;
    double v = 0.5;
    for (int i = 0; i < 7; ++i)
        v = s.apply(v, 15);
    QCOMPARE(v, 0.5);
    QCOMPARE(s.apply(v, 15), 0.55);
}

void TestVolumeScroll::limitsAndNoVolume()
{
    VolumeScroll s;
    QCOMPARE(s.apply(1.0, 120), 1.0);
    QCOMPARE(s.apply(0.02, -120), 0.0);
    QCOMPARE(s.apply(-1.0, 120), -1.0);   // o player não informa volume
}

void TestVolumeScroll::reversingDropsLeftover()
{
    VolumeScroll s;
    s.apply(0.5, 90);
    QCOMPARE(s.apply(0.5, -40), 0.5);
    QCOMPARE(s.apply(0.5, -80), 0.45);
}

QTEST_GUILESS_MAIN(TestVolumeScroll)
#include "tst_volumescroll.moc"

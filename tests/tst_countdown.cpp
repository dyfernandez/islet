// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa como o timer entende o que o usuário digita ("10", "1h30", "25:00"...).
#include <QtTest>

#include "features/countdown.h"

class TestCountdown : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }   // não toca no timer de verdade
    void parseSeconds_data();
    void parseSeconds();
    void startingSignals();
};

void TestCountdown::parseSeconds_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("expected");

    // Número solto = minutos.
    QTest::newRow("minutos soltos") << "10" << 600;
    QTest::newRow("com sufixo m") << "10m" << 600;
    QTest::newRow("com sufixo min") << "7min" << 420;
    QTest::newRow("segundos") << "90s" << 90;
    QTest::newRow("horas e minutos") << "1h30m" << 5400;
    QTest::newRow("horas e minutos sem m") << "1h30" << 5400;
    QTest::newRow("só horas") << "2h" << 7200;
    QTest::newRow("minutos:segundos") << "25:00" << 1500;
    QTest::newRow("espaços e maiúsculas") << "  1H 30M " << 5400;

    // O que não é duração (ou é grande demais) volta -1.
    QTest::newRow("vazio") << "" << -1;
    QTest::newRow("só espaços") << "   " << -1;
    QTest::newRow("texto") << "abc" << -1;
    QTest::newRow("zero") << "0" << -1;
    QTest::newRow("negativo") << "-5" << -1;
    QTest::newRow("segundos demais no mm:ss") << "5:999" << -1;
}

void TestCountdown::parseSeconds()
{
    QFETCH(QString, text);
    QFETCH(int, expected);
    QCOMPARE(Countdown::parseSeconds(text), expected);
}

void TestCountdown::startingSignals()
{
    Countdown countdown;
    QSignalSpy started(&countdown, &Countdown::started);
    countdown.startSeconds(60);
    QCOMPARE(started.count(), 1);
    countdown.startSeconds(0);   // inválido: não começa
    QCOMPARE(started.count(), 1);
    countdown.cancel();
}

QTEST_MAIN(TestCountdown)
#include "tst_countdown.moc"

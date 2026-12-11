// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa como a ilha entende uma chamada que o celular conta.
#include <QtTest>

#include "core/calltracker.h"

class TestCallTracker : public QObject
{
    Q_OBJECT

private slots:
    void kinds_data();
    void kinds();
    void who_data();
    void who();
    void describeForQml();
};

void TestCallTracker::kinds_data()
{
    QTest::addColumn<QString>("event");
    QTest::addColumn<int>("expected");
    QTest::newRow("tocando") << "callReceived" << int(CallTracker::Ringing);
    QTest::newRow("perdida") << "missedCall" << int(CallTracker::Missed);
    QTest::newRow("atendida") << "callAnswered" << int(CallTracker::Ended);
    QTest::newRow("qualquer outra coisa") << "talking" << int(CallTracker::Ended);
    QTest::newRow("vazio") << "" << int(CallTracker::Ended);
}

void TestCallTracker::kinds()
{
    QFETCH(QString, event);
    QFETCH(int, expected);
    QCOMPARE(int(CallTracker::interpret(event, "123", "Ana").kind), expected);
}

void TestCallTracker::who_data()
{
    QTest::addColumn<QString>("number");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("who");
    QTest::addColumn<QString>("detail");

    QTest::newRow("contato salvo: nome em cima, número embaixo") << "+55 65 99999-0000" << "Mãe" << "Mãe" << "+55 65 99999-0000";
    QTest::newRow("sem contato: o nome vem igual ao número, mostra uma vez") << "+55 65 3333-1111" << "+55 65 3333-1111" << "+55 65 3333-1111" << "";
    QTest::newRow("só o número") << "+55 65 3333-1111" << "" << "+55 65 3333-1111" << "";
    QTest::newRow("número oculto, com nome") << "unknown number" << "Ana" << "Ana" << "";
    QTest::newRow("número oculto, sem nome") << "unknown number" << "" << "Número desconhecido" << "";
    QTest::newRow("tudo vazio") << "" << "" << "Número desconhecido" << "";
    QTest::newRow("maiúsculas no 'unknown number'") << "Unknown Number" << "" << "Número desconhecido" << "";
    QTest::newRow("nome 'unknown number' e número real") << "123" << "unknown number" << "123" << "";
}

void TestCallTracker::who()
{
    QFETCH(QString, number);
    QFETCH(QString, name);
    QFETCH(QString, who);
    QFETCH(QString, detail);
    const CallTracker::Call call = CallTracker::interpret("callReceived", number, name);
    QCOMPARE(call.who, who);
    QCOMPARE(call.detail, detail);
}

void TestCallTracker::describeForQml()
{
    CallTracker tracker;
    const QVariantMap map = tracker.describe("missedCall", "123", "Ana");
    QCOMPARE(map.value("kind").toInt(), int(CallTracker::Missed));
    QCOMPARE(map.value("who").toString(), QStringLiteral("Ana"));
    QCOMPARE(map.value("detail").toString(), QStringLiteral("123"));
}

QTEST_MAIN(TestCallTracker)
#include "tst_calltracker.moc"

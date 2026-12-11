// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa como a ilha acha o monitor principal a partir da saída do `kscreen-doctor -j`.
#include <QtTest>

#include "app/screenpicker.h"

class TestScreenPicker : public QObject
{
    Q_OBJECT

private slots:
    void primary_data();
    void primary();
    void forcedFlag();
};

void TestScreenPicker::primary_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QString>("expected");

    QTest::newRow("menor prioridade vence")
        << QByteArray(R"({"outputs":[
              {"name":"DP-1","enabled":true,"priority":2},
              {"name":"HDMI-A-4","enabled":true,"priority":1}]})")
        << "HDMI-A-4";
    QTest::newRow("monitor desligado é ignorado, mesmo com prioridade melhor")
        << QByteArray(R"({"outputs":[
              {"name":"DP-1","enabled":false,"priority":1},
              {"name":"HDMI-A-4","enabled":true,"priority":3}]})")
        << "HDMI-A-4";
    QTest::newRow("um monitor só") << QByteArray(R"({"outputs":[{"name":"eDP-1","enabled":true,"priority":1}]})") << "eDP-1";
    QTest::newRow("todos desligados") << QByteArray(R"({"outputs":[{"name":"DP-1","enabled":false,"priority":1}]})") << "";
    QTest::newRow("sem a lista") << QByteArray("{}") << "";
    QTest::newRow("lixo no lugar do JSON") << QByteArray("não é json") << "";
    QTest::newRow("vazio") << QByteArray() << "";
}

void TestScreenPicker::primary()
{
    QFETCH(QByteArray, json);
    QFETCH(QString, expected);
    QCOMPARE(ScreenPicker::primaryFromKscreenJson(json), expected);
}

void TestScreenPicker::forcedFlag()
{
    QVERIFY(!ScreenPicker().isForced());
    const ScreenPicker forced(QStringLiteral("HDMI-A-1"));
    QVERIFY(forced.isForced());
    QCOMPARE(forced.forcedName(), QStringLiteral("HDMI-A-1"));
}

QTEST_MAIN(TestScreenPicker)
#include "tst_screenpicker.moc"

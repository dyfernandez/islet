// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa como a ilha entende a resposta do `systemctl --user is-enabled islet.service`.
#include <QtTest>

#include "settings/autostart.h"

class TestAutostart : public QObject
{
    Q_OBJECT

private slots:
    void parse_data();
    void parse();
};

void TestAutostart::parse_data()
{
    QTest::addColumn<QString>("output");
    QTest::addColumn<bool>("available");
    QTest::addColumn<bool>("enabled");

    QTest::newRow("ligado") << "enabled\n" << true << true;
    QTest::newRow("desligado") << "disabled\n" << true << false;
    QTest::newRow("sem quebra de linha") << "enabled" << true << true;
    QTest::newRow("estático (existe, não liga)") << "static\n" << true << false;
    QTest::newRow("não instalado") << "not-found\n" << false << false;
    QTest::newRow("vazio") << "" << false << false;
    QTest::newRow("só espaços") << "  \n" << false << false;
}

void TestAutostart::parse()
{
    QFETCH(QString, output);
    QFETCH(bool, available);
    QFETCH(bool, enabled);
    const Autostart::State state = Autostart::parseIsEnabled(output);
    QCOMPARE(state.available, available);
    QCOMPARE(state.enabled, enabled);
}

QTEST_MAIN(TestAutostart)
#include "tst_autostart.moc"

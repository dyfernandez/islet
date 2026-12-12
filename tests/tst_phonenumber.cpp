// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa quando o título de uma chamada vira um telefone pesquisável.
#include <QtTest>

#include "core/phonenumber.h"

class TestPhoneNumber : public QObject
{
    Q_OBJECT

private slots:
    void searchUrl_data();
    void searchUrl();
};

void TestPhoneNumber::searchUrl_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");
    const QString base = "https://duckduckgo.com/?q=";

    QTest::newRow("internacional com espaços") << "+55 65 3333-1111" << base + "%2B556533331111";
    QTest::newRow("com parênteses") << "(65) 99999-0000" << base + "65999990000";
    QTest::newRow("só dígitos") << "6533331111" << base + "6533331111";
    QTest::newRow("com pontos") << "+1.415.555.0100" << base + "%2B14155550100";
    QTest::newRow("espaço nas pontas") << "  +55 65 3333-1111 " << base + "%2B556533331111";
    QTest::newRow("oito dígitos, o mínimo") << "3333-1111" << base + "33331111";
    QTest::newRow("quinze dígitos, o máximo") << "+123456789012345" << base + "%2B123456789012345";

    QTest::newRow("nome de contato") << "Mãe" << "";
    QTest::newRow("número oculto") << "Número desconhecido" << "";
    QTest::newRow("unknown number") << "unknown number" << "";
    QTest::newRow("curto demais (código da operadora)") << "1234567" << "";
    QTest::newRow("longo demais") << "+1234567890123456" << "";
    QTest::newRow("nome com número junto") << "Ana 65 3333-1111" << "";
    QTest::newRow("mais no meio") << "55+65 3333-1111" << "";
    QTest::newRow("vazio") << "" << "";
    QTest::newRow("só separadores") << "---" << "";
}

void TestPhoneNumber::searchUrl()
{
    QFETCH(QString, text);
    QFETCH(QString, expected);
    QCOMPARE(PhoneNumber::searchUrl(text), expected);
}

QTEST_MAIN(TestPhoneNumber)
#include "tst_phonenumber.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa quem é VIP: nome como palavra inteira no título, ou remetente no começo do corpo.
#include <QtTest>

#include "core/viplist.h"

class TestVipList : public QObject
{
    Q_OBJECT

private slots:
    void matches_data();
    void matches();
};

void TestVipList::matches_data()
{
    QTest::addColumn<QStringList>("names");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("body");
    QTest::addColumn<bool>("expected");

    QTest::newRow("nome no título") << QStringList{"Ana"} << "Ana Souza" << "" << true;
    QTest::newRow("acento não importa") << QStringList{"joao"} << "João" << "" << true;
    QTest::newRow("remetente no grupo") << QStringList{"Ana"} << "Família" << "Ana: cheguei" << true;
    QTest::newRow("só parte de outro nome") << QStringList{"Ana"} << "Mariana" << "" << false;
    QTest::newRow("citada no meio do texto") << QStringList{"Ana"} << "Família" << "Bia: a Ana chegou" << false;
    QTest::newRow("texto sem remetente") << QStringList{"Ana"} << "Loja" << "Ana, seu pedido saiu" << false;
    QTest::newRow("nome com parênteses") << QStringList{"Zé (obra)"} << "Zé (obra)" << "" << true;
    QTest::newRow("nome só de espaços") << QStringList{"   "} << "Qualquer um" << "" << false;
    QTest::newRow("lista vazia") << QStringList{} << "Ana" << "" << false;
}

void TestVipList::matches()
{
    QFETCH(QStringList, names);
    QFETCH(QString, title);
    QFETCH(QString, body);
    QFETCH(bool, expected);
    QCOMPARE(VipList::matches(names, title, body), expected);
}

QTEST_MAIN(TestVipList)
#include "tst_viplist.moc"

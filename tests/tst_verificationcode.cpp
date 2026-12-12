// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a busca do código de verificação no texto de um aviso.
#include <QtTest>

#include "core/verificationcode.h"

class TestVerificationCode : public QObject
{
    Q_OBJECT

private slots:
    void find_data();
    void find();
};

void TestVerificationCode::find_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");

    // Códigos de verdade, em português e em inglês.
    QTest::newRow("pt, código de verificação") << "Seu código de verificação é 482913" << "482913";
    QTest::newRow("en, verification code") << "Your verification code is 123456" << "123456";
    QTest::newRow("prefixo G-") << "G-123456 is your Google verification code." << "123456";
    QTest::newRow("grupos com espaço") << "Use 123 456 as your Instagram code" << "123456";
    QTest::newRow("grupos com hífen") << "Seu código é 482-913" << "482913";
    QTest::newRow("quatro dígitos") << "Código: 4821. Não compartilhe." << "4821";
    QTest::newRow("senha temporária") << "Sua senha temporária: 7391 (válida por 5 min)" << "7391";
    QTest::newRow("zeros à esquerda") << "Your PIN is 0042" << "0042";
    QTest::newRow("oito dígitos") << "Seu código de acesso: 12345678" << "12345678";
    QTest::newRow("com hora depois") << "Código 482913. Válido até 18:40" << "482913";
    QTest::newRow("depois de um telefone") << "Enviamos o código para +55 65 99999-0000: 884213" << "884213";
    QTest::newRow("depois de um valor") << "Compra de R$ 1500 aprovada, código 5521" << "5521";
    QTest::newRow("depois de um decimal") << "Compra de 1.234,56 aprovada, código 5521" << "5521";
    QTest::newRow("ano só se não houver outro") << "Seu código é 2026 e vale 10 minutos" << "2026";
    QTest::newRow("ano não ganha de código") << "Em 2026, seu código é 482913" << "482913";

    // O que NÃO é código.
    QTest::newRow("sem palavra de código") << "Ana: me liga no 65 99999-0000, é urgente" << "";
    QTest::newRow("número de pedido sem a palavra") << "Seu pedido 482913 saiu para entrega" << "";
    QTest::newRow("só preço") << "Seu pedido de R$ 1500 foi confirmado" << "";
    QTest::newRow("só telefone") << "Código de área do contato: +55 65 99999-0000" << "";
    QTest::newRow("longo demais") << "Seu código 1234567890" << "";
    QTest::newRow("curto demais") << "Seu código é 123" << "";
    QTest::newRow("porcentagem") << "Seu código promocional dá 2500% de desconto" << "";
    QTest::newRow("texto vazio") << "" << "";
}

void TestVerificationCode::find()
{
    QFETCH(QString, text);
    QFETCH(QString, expected);
    QCOMPARE(VerificationCode::find(text), expected);
}

QTEST_MAIN(TestVerificationCode)
#include "tst_verificationcode.moc"

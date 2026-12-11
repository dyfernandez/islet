// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa as contas do movimento reduzido: a escala do Plasma e a escolha do usuário.
#include <QtTest>

#include "settings/config.h"
#include "settings/motionpreferences.h"

class TestMotionPreferences : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void scale_data();
    void scale();
    void effectiveReduce_data();
    void effectiveReduce();
    void duration_data();
    void duration();
    void followsTheUserSetting();
};

void TestMotionPreferences::initTestCase()
{
    // O Config grava em disco: no modo de teste vai para uma pasta falsa, não para o
    // islet.conf de verdade do usuário.
    QStandardPaths::setTestModeEnabled(true);
}

void TestMotionPreferences::scale_data()
{
    QTest::addColumn<QVariant>("kde");
    QTest::addColumn<QString>("dev");   // "" = variável não definida
    QTest::addColumn<qreal>("expected");

    QTest::newRow("sem nada: velocidade normal") << QVariant() << "" << 1.0;
    QTest::newRow("Plasma pela metade") << QVariant(QStringLiteral("0.5")) << "" << 0.5;
    QTest::newRow("Plasma sem animação") << QVariant(QStringLiteral("0")) << "" << 0.0;
    QTest::newRow("valor ilegível no Plasma") << QVariant(QStringLiteral("abc")) << "" << 1.0;
    QTest::newRow("Plasma acima do limite") << QVariant(QStringLiteral("100")) << "" << 10.0;
    QTest::newRow("Plasma negativo") << QVariant(QStringLiteral("-1")) << "" << 0.0;
    QTest::newRow("desenvolvedor vence o Plasma") << QVariant(QStringLiteral("0.5")) << "8" << 8.0;
    QTest::newRow("desenvolvedor acima do limite") << QVariant() << "50" << 20.0;
    QTest::newRow("desenvolvedor ilegível é ignorado") << QVariant(QStringLiteral("0.5")) << "x" << 0.5;
}

void TestMotionPreferences::scale()
{
    QFETCH(QVariant, kde);
    QFETCH(QString, dev);
    QFETCH(qreal, expected);
    const std::optional<QString> override = dev.isEmpty() ? std::nullopt : std::optional<QString>(dev);
    QCOMPARE(MotionPreferences::scaleFrom(kde, override), expected);
}

void TestMotionPreferences::effectiveReduce_data()
{
    QTest::addColumn<qreal>("scale");
    QTest::addColumn<bool>("userSetting");
    QTest::addColumn<bool>("expected");

    QTest::newRow("normal, sem pedido") << 1.0 << false << false;
    QTest::newRow("normal, usuário pediu") << 1.0 << true << true;
    QTest::newRow("Plasma sem animação") << 0.0 << false << true;
    QTest::newRow("os dois") << 0.0 << true << true;
}

void TestMotionPreferences::effectiveReduce()
{
    QFETCH(qreal, scale);
    QFETCH(bool, userSetting);
    QFETCH(bool, expected);
    QCOMPARE(MotionPreferences::effectiveReduce(scale, userSetting), expected);
}

void TestMotionPreferences::duration_data()
{
    QTest::addColumn<int>("ms");
    QTest::addColumn<qreal>("scale");
    QTest::addColumn<bool>("reduce");
    QTest::addColumn<int>("expected");
    QTest::newRow("velocidade normal") << 520 << 1.0 << false << 520;
    QTest::newRow("o dobro mais lento") << 200 << 2.0 << false << 400;
    QTest::newRow("arredonda") << 100 << 1.5 << false << 150;
    QTest::newRow("Plasma sem animação: instantâneo") << 520 << 0.0 << false << 0;
    QTest::newRow("movimento reduzido: fade curto") << 520 << 1.0 << true << 120;
    QTest::newRow("sem animação vence o reduzido") << 520 << 0.0 << true << 0;
}

void TestMotionPreferences::duration()
{
    QFETCH(int, ms);
    QFETCH(qreal, scale);
    QFETCH(bool, reduce);
    QFETCH(int, expected);
    QCOMPARE(MotionPreferences::durationFor(ms, scale, reduce), expected);
}

void TestMotionPreferences::followsTheUserSetting()
{
    Config config;
    config.setReduceMotionSetting(false);
    MotionPreferences motion(&config);
    const bool plasmaOff = motion.scale() <= 0.0;   // o resultado depende do kdeglobals do teste
    QSignalSpy spy(&motion, &MotionPreferences::changed);
    config.setReduceMotionSetting(true);
    QVERIFY(motion.reduce());
    config.setReduceMotionSetting(false);
    QCOMPARE(motion.reduce(), plasmaOff);
    config.setReduceMotionSetting(false);   // fim: deixa a pasta falsa limpa
}

QTEST_MAIN(TestMotionPreferences)
#include "tst_motionpreferences.moc"

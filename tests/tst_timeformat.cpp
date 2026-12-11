// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa como a ilha escreve tempo.
#include <QtTest>

#include "core/timeformat.h"

class TestTimeFormat : public QObject
{
    Q_OBJECT

private slots:
    void remaining_data();
    void remaining();
    void duration_data();
    void duration();
    void clock_data();
    void clock();
};

void TestTimeFormat::remaining_data()
{
    QTest::addColumn<qint64>("ms");
    QTest::addColumn<QString>("expected");
    QTest::newRow("zero") << qint64(0) << "0:00";
    QTest::newRow("arredonda para cima") << qint64(90500) << "1:31";
    QTest::newRow("um milissegundo ainda é 1 s") << qint64(1) << "0:01";
    QTest::newRow("exato") << qint64(600000) << "10:00";
    QTest::newRow("com horas") << qint64(3661000) << "1:01:01";
    QTest::newRow("uma hora cravada") << qint64(3600000) << "1:00:00";
}

void TestTimeFormat::remaining()
{
    QFETCH(qint64, ms);
    QFETCH(QString, expected);
    QCOMPARE(TimeFormat::remaining(ms), expected);
}

void TestTimeFormat::duration_data()
{
    QTest::addColumn<qint64>("ms");
    QTest::addColumn<QString>("expected");
    QTest::newRow("5 min") << qint64(300000) << "5 min";
    QTest::newRow("minuto e segundos") << qint64(90000) << "1 min 30 s";
    QTest::newRow("hora e minutos") << qint64(5400000) << "1 h 30 min";
    QTest::newRow("só segundos") << qint64(10000) << "10 s";
    QTest::newRow("hora, minuto e segundo") << qint64(3661000) << "1 h 1 min 1 s";
    QTest::newRow("arredonda 1,5 s para 2") << qint64(1500) << "2 s";
    QTest::newRow("zero") << qint64(0) << "";
}

void TestTimeFormat::duration()
{
    QFETCH(qint64, ms);
    QFETCH(QString, expected);
    QCOMPARE(TimeFormat::duration(ms), expected);
}

void TestTimeFormat::clock_data()
{
    QTest::addColumn<int>("seconds");
    QTest::addColumn<QString>("expected");
    QTest::newRow("zero") << 0 << "0:00";
    QTest::newRow("83") << 83 << "1:23";
    QTest::newRow("segundos de um dígito") << 65 << "1:05";
    QTest::newRow("passa de uma hora") << 3725 << "62:05";
}

void TestTimeFormat::clock()
{
    QFETCH(int, seconds);
    QFETCH(QString, expected);
    QCOMPARE(TimeFormat::clock(seconds), expected);
}

QTEST_MAIN(TestTimeFormat)
#include "tst_timeformat.moc"

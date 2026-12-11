// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a leitura dos argumentos do `islet`.
#include <QtTest>

#include "app/commandline.h"

class TestCommandLine : public QObject
{
    Q_OBJECT

private slots:
    void noArguments();
    void flags();
    void screen();
    void timerWithLabel();
    void invalidTimer_data();
    void invalidTimer();
    void unknownOption();
    void doctor();
    void snapshot();
};

// O primeiro argumento é o nome do programa, como em app.arguments().
static QStringList args(const QStringList &rest) { return QStringList{QStringLiteral("islet")} + rest; }

void TestCommandLine::noArguments()
{
    CommandLine cli;
    QVERIFY(cli.parse(args({})));
    QVERIFY(!cli.settings() && !cli.toggle() && !cli.demo() && !cli.hasTimer());
    QVERIFY(!cli.screen().has_value());
}

void TestCommandLine::flags()
{
    CommandLine cli;
    QVERIFY(cli.parse(args({"--settings", "--toggle", "--demo"})));
    QVERIFY(cli.settings());
    QVERIFY(cli.toggle());
    QVERIFY(cli.demo());
    QVERIFY(!cli.hasTimer());
}

void TestCommandLine::screen()
{
    CommandLine cli;
    QVERIFY(cli.parse(args({"--screen", "HDMI-A-1"})));
    QCOMPARE(cli.screen().value_or(QString()), QStringLiteral("HDMI-A-1"));
}

void TestCommandLine::timerWithLabel()
{
    CommandLine cli;
    QVERIFY(cli.parse(args({"--timer", "10m", "massa", "de", "pizza"})));
    QVERIFY(cli.hasTimer());
    QCOMPARE(cli.timerSpec(), QStringLiteral("10m"));
    QCOMPARE(cli.timerLabel(), QStringLiteral("massa de pizza"));
}

void TestCommandLine::invalidTimer_data()
{
    QTest::addColumn<QString>("spec");
    QTest::newRow("texto") << "abc";
    QTest::newRow("zero") << "0";
    QTest::newRow("grande demais (mais de 24 h)") << "25h";
}

void TestCommandLine::invalidTimer()
{
    QFETCH(QString, spec);
    CommandLine cli;
    QVERIFY(!cli.parse(args({"--timer", spec})));
    QVERIFY(cli.errorText().contains(spec));
}

void TestCommandLine::unknownOption()
{
    CommandLine cli;
    QVERIFY(!cli.parse(args({"--nao-existe"})));
    QVERIFY(!cli.errorText().isEmpty());
}

void TestCommandLine::doctor()
{
    CommandLine cli;
    QVERIFY(cli.parse({"islet", "doctor"}));
    QVERIFY(cli.doctor());
    // "doctor" como nome de um timer não é o comando.
    CommandLine timer;
    QVERIFY(timer.parse({"islet", "--timer", "10m", "doctor"}));
    QVERIFY(!timer.doctor());
    CommandLine plain;
    QVERIFY(plain.parse({"islet"}));
    QVERIFY(!plain.doctor());
}

void TestCommandLine::snapshot()
{
    CommandLine cli;
    QVERIFY(cli.parse(args({"--snapshot", "/tmp/quadros"})));
    QCOMPARE(cli.snapshotDir(), QString("/tmp/quadros"));

    CommandLine plain;
    QVERIFY(plain.parse(args({})));
    QVERIFY(!plain.snapshotDir().has_value());
}

QTEST_MAIN(TestCommandLine)
#include "tst_commandline.moc"

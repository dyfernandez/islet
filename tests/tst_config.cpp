// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o Config: filtros de notificação (apps e títulos ignorados), início e respostas prontas.
#include <QtTest>

#include "core/quickreplies.h"
#include "settings/config.h"

class TestConfig : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();
    void ignoredApp();
    void ignoredTitleFragment();
    void nothingIgnoredByDefault();
    void welcomeOnlyOnce();
    void listIsTrimmed();
    void homeTriggerRejectsUnknown();
    void quickRepliesDefaultThenCustom();
    void vipNamesPersist();
    void timerAndFocusMemory();
    void vipMatchesConfiguredNames();
};

void TestConfig::initTestCase()
{
    // Pasta falsa: nunca toca no islet.conf de verdade do usuário.
    QStandardPaths::setTestModeEnabled(true);
}

void TestConfig::cleanup()
{
    Config config;
    config.setIgnoredApps({});
    config.setIgnoredTitles({});
    config.setHomeTrigger(QStringLiteral("edge"));
    config.resetQuickReplies();
    config.setVipNames({});
}

void TestConfig::quickRepliesDefaultThenCustom()
{
    Config config;
    // Sem mexer: as de fábrica.
    QCOMPARE(config.quickReplies(), QuickReplies::defaults());
    // Mexeu: vale o que ele pôs (limpo), inclusive emoji.
    config.setQuickReplies({"  Já vou  ", "👍", "👍", ""});
    QCOMPARE(config.quickReplies(), QStringList({"Já vou", "👍"}));
    // Lido por outra instância (do arquivo).
    Config other;
    QCOMPARE(other.quickReplies(), QStringList({"Já vou", "👍"}));
    // Esvaziou: sem botões (não volta às de fábrica).
    config.setQuickReplies({});
    QVERIFY(config.quickReplies().isEmpty());
    // Restaurar: volta às de fábrica.
    config.resetQuickReplies();
    QCOMPARE(config.quickReplies(), QuickReplies::defaults());
}

void TestConfig::welcomeOnlyOnce()
{
    // As boas-vindas aparecem na primeira execução e nunca mais (nem em outra instância).
    Config first;
    {
        QSettings file(first.filePath(), QSettings::IniFormat);
        file.remove(QStringLiteral("Welcome"));
        file.sync();
    }
    first.reload();
    QVERIFY(first.takeWelcome());
    QVERIFY(!first.takeWelcome());
    Config second;
    QVERIFY(!second.takeWelcome());
}

void TestConfig::nothingIgnoredByDefault()
{
    Config config;
    QVERIFY(!config.isIgnored(QStringLiteral("Qualquer app"), QStringLiteral("Qualquer título")));
}

void TestConfig::ignoredApp()
{
    Config config;
    config.setIgnoredApps({QStringLiteral("Home Assistant")});
    QVERIFY(config.isIgnored(QStringLiteral("Home Assistant"), QStringLiteral("x")));
    QVERIFY(config.isIgnored(QStringLiteral("home assistant"), QStringLiteral("x")));   // maiúsculas não importam
    QVERIFY(!config.isIgnored(QStringLiteral("Home Assistant 2"), QStringLiteral("x")));   // o nome inteiro
    QVERIFY(!config.isIgnored(QStringLiteral("Chat"), QStringLiteral("Home Assistant")));  // o título não conta como app
}

void TestConfig::ignoredTitleFragment()
{
    Config config;
    config.setIgnoredTitles({QStringLiteral("Updating sensors")});
    QVERIFY(config.isIgnored(QStringLiteral("App"), QStringLiteral("Updating sensors")));
    QVERIFY(config.isIgnored(QStringLiteral("App"), QStringLiteral("xx UPDATING SENSORS yy")));   // trecho, sem caixa
    QVERIFY(!config.isIgnored(QStringLiteral("App"), QStringLiteral("Updating")));
}

void TestConfig::listIsTrimmed()
{
    Config config;
    config.setIgnoredApps({QStringLiteral("  Chat  "), QStringLiteral("   "), QStringLiteral("Mail")});
    QCOMPARE(config.ignoredApps(), QStringList({QStringLiteral("Chat"), QStringLiteral("Mail")}));
}

void TestConfig::homeTriggerRejectsUnknown()
{
    Config config;
    QCOMPARE(config.homeTrigger(), QStringLiteral("edge"));
    config.setHomeTrigger(QStringLiteral("rest"));
    QCOMPARE(config.homeTrigger(), QStringLiteral("rest"));
    config.setHomeTrigger(QStringLiteral("bobagem"));   // inválido: ignorado
    QCOMPARE(config.homeTrigger(), QStringLiteral("rest"));
}

void TestConfig::vipNamesPersist()
{
    Config config;
    QVERIFY(config.vipNames().isEmpty());
    config.setVipNames({QStringLiteral("  Ana  "), QStringLiteral("")});
    Config other;   // lido do arquivo
    QCOMPARE(other.vipNames(), QStringList({QStringLiteral("Ana")}));
}

void TestConfig::vipMatchesConfiguredNames()
{
    Config config;
    QVERIFY(!config.isVip(QStringLiteral("Ana"), QString()));
    config.setVipNames({QStringLiteral("Ana")});
    QVERIFY(config.isVip(QStringLiteral("Ana Souza"), QString()));
    QVERIFY(!config.isVip(QStringLiteral("Mariana"), QString()));
}

void TestConfig::timerAndFocusMemory()
{
    Config config;
    {
        QSettings file(config.filePath(), QSettings::IniFormat);
        file.remove(QStringLiteral("Focus"));
        file.remove(QStringLiteral("Timer"));
    }
    config.reload();
    QCOMPARE(config.longBreakMinutes(), 15);
    QCOMPARE(config.lastFocusPreset(), QStringLiteral("25+5"));
    QCOMPARE(config.lastTimerSeconds(), 1500);
    config.setLongBreakMinutes(30);
    config.setLongBreakMinutes(7);   // não é uma das opções: ignorado
    config.setLastFocusPreset(QStringLiteral("50+10"));
    config.setLastTimerSeconds(300);
    Config other;
    QCOMPARE(other.longBreakMinutes(), 30);
    QCOMPARE(other.lastFocusPreset(), QStringLiteral("50+10"));
    QCOMPARE(other.lastTimerSeconds(), 300);
}

QTEST_MAIN(TestConfig)
#include "tst_config.moc"

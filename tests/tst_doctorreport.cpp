// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o que o `islet doctor` conclui de cada situação do sistema.
#include <QtTest>

#include "core/doctorreport.h"

namespace {
// Um sistema saudável: tudo que o doctor confere está certo.
DoctorFacts healthy()
{
    DoctorFacts f;
    f.sessionType = "wayland";
    f.waylandDisplay = "wayland-0";
    f.desktop = "KDE";
    f.sessionBusConnected = true;
    f.notificationServiceFound = true;
    f.kdeConnectRunning = true;
    f.pairedDevices = 1;
    f.mediaPlayers = 2;
    f.serviceState = "enabled";
    f.serviceActive = true;
    f.isletRunning = true;
    return f;
}

int count(const std::vector<DoctorCheck> &checks, DoctorCheck::Level level)
{
    int n = 0;
    for (const DoctorCheck &c : checks)
        if (c.level == level)
            ++n;
    return n;
}
}

class TestDoctorReport : public QObject
{
    Q_OBJECT

private slots:
    void healthySystemIsAllGreen();
    void x11IsAFailure();
    void missingBusIsAFailure();
    void phoneProblemsAreOnlyWarnings();
    void serviceStates();
    void renderShowsHintsOnlyWhenNeeded();
};

void TestDoctorReport::healthySystemIsAllGreen()
{
    const auto checks = DoctorReport::build(healthy());
    QCOMPARE(count(checks, DoctorCheck::Warning), 0);
    QVERIFY(!DoctorReport::hasFailure(checks));
}

void TestDoctorReport::x11IsAFailure()
{
    DoctorFacts f = healthy();
    f.sessionType = "x11";
    f.waylandDisplay.clear();
    const auto checks = DoctorReport::build(f);
    QVERIFY(DoctorReport::hasFailure(checks));
    QVERIFY(DoctorReport::render(checks).contains("Plasma (Wayland)"));
}

void TestDoctorReport::missingBusIsAFailure()
{
    DoctorFacts f = healthy();
    f.sessionBusConnected = false;
    QVERIFY(DoctorReport::hasFailure(DoctorReport::build(f)));
}

void TestDoctorReport::phoneProblemsAreOnlyWarnings()
{
    // O KDE Connect é opcional: sem ele ou sem celular pareado o doctor avisa, não reprova.
    DoctorFacts f = healthy();
    f.kdeConnectRunning = false;
    auto checks = DoctorReport::build(f);
    QCOMPARE(count(checks, DoctorCheck::Warning), 1);
    QVERIFY(!DoctorReport::hasFailure(checks));

    f = healthy();
    f.pairedDevices = 0;
    checks = DoctorReport::build(f);
    QCOMPARE(count(checks, DoctorCheck::Warning), 1);
    QVERIFY(DoctorReport::render(checks).contains("Pair your phone"));
}

void TestDoctorReport::serviceStates()
{
    DoctorFacts f = healthy();
    f.serviceState = "disabled";
    f.isletRunning = false;
    const auto checks = DoctorReport::build(f);
    QCOMPARE(count(checks, DoctorCheck::Warning), 2);   // não inicia com a sessão e não está rodando
    QVERIFY(!DoctorReport::hasFailure(checks));
    QVERIFY(DoctorReport::render(checks).contains("systemctl --user enable --now islet"));

    f.serviceState = "not-found";
    QVERIFY(DoctorReport::render(DoctorReport::build(f)).contains("not installed"));
}

void TestDoctorReport::renderShowsHintsOnlyWhenNeeded()
{
    const QString ok = DoctorReport::render(DoctorReport::build(healthy()));
    QVERIFY(!ok.contains("    "));   // sem dica quando está tudo certo
    QVERIFY(ok.startsWith(QString::fromUtf8("✔")));
}

QTEST_MAIN(TestDoctorReport)
#include "tst_doctorreport.moc"

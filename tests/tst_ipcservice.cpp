// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa os comandos que a ilha aceita de fora (sem D-Bus de verdade).
#include <QtTest>

#include "app/ipcservice.h"
#include "features/countdown.h"

class TestIpcService : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void startTimerValid();
    void startTimerInvalid();
    void toggleHomeEmits();
    void openEmitsSettingsRequested();
};

void TestIpcService::initTestCase()
{
    // O Countdown grava o timer em disco: no modo de teste isso vai para uma pasta
    // falsa e nunca toca no timer.json de verdade do usuário.
    QStandardPaths::setTestModeEnabled(true);
}

void TestIpcService::startTimerValid()
{
    Countdown countdown;
    IpcService ipc(&countdown);
    QVERIFY(ipc.startTimer(QStringLiteral("10m"), QStringLiteral("massa")));
    QVERIFY(countdown.active());
    QCOMPARE(countdown.label(), QStringLiteral("massa"));
    QCOMPARE(countdown.durationMs(), qint64(600000));
    countdown.cancel();
}

void TestIpcService::startTimerInvalid()
{
    Countdown countdown;
    IpcService ipc(&countdown);
    QVERIFY(!ipc.startTimer(QStringLiteral("abc"), QString()));
    QVERIFY(!countdown.active());
}

void TestIpcService::toggleHomeEmits()
{
    Countdown countdown;
    IpcService ipc(&countdown);
    QSignalSpy spy(&ipc, &IpcService::homeToggleRequested);
    ipc.toggleHome();
    QCOMPARE(spy.count(), 1);
}

void TestIpcService::openEmitsSettingsRequested()
{
    Countdown countdown;
    IpcService ipc(&countdown);
    QSignalSpy spy(&ipc, &IpcService::settingsRequested);
    ipc.open();
    QCOMPARE(spy.count(), 1);
}

QTEST_MAIN(TestIpcService)
#include "tst_ipcservice.moc"

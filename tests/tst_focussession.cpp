// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa os ciclos do foco com um relógio de mentira: ninguém espera 25 minutos.
#include <QtTest>

#include "core/focussession.h"

class TestFocusSession : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void parsePreset();
    void fullRun();
    void pauseAndCancel();
    void sleepingThroughEndsFocus();
    void survivesRestart();
    void expiredWhileClosed();

private:
    QString file() const { return m_dir->filePath("focus.json"); }
    std::function<qint64()> clock() { return [this] { return m_now; }; }
    void advance(FocusSession &s, int seconds) { m_now += seconds * 1000LL; s.onTick(); }

    std::unique_ptr<QTemporaryDir> m_dir;
    qint64 m_now = 0;
};

void TestFocusSession::init()
{
    m_dir = std::make_unique<QTemporaryDir>();
    m_now = 1'000'000;
}

void TestFocusSession::parsePreset()
{
    int work = 0, rest = 0;
    QVERIFY(FocusSession::parsePreset("30+5", work, rest));
    QCOMPARE(work, 1800);
    QCOMPARE(rest, 300);
    QVERIFY(FocusSession::parsePreset(" 50 + 10 ", work, rest));
    for (const char *bad : {"25", "+5", "0+5", "25+0", "abc", "", "25+5+5"})
        QVERIFY2(!FocusSession::parsePreset(bad, work, rest), bad);
}

void TestFocusSession::fullRun()
{
    FocusSession s(file(), clock());
    QSignalSpy started(&s, &FocusSession::started);
    QSignalSpy silence(&s, &FocusSession::silencingChanged);
    QSignalSpy notice(&s, &FocusSession::phaseChanged);
    QVERIFY(!s.start("bobagem"));
    QVERIFY(s.start("25+5"));
    QCOMPARE(started.count(), 1);
    QCOMPARE(s.phase(), FocusSession::Work);
    QCOMPARE(s.cycle(), 1);
    QVERIFY(s.silencing());
    QCOMPARE(s.label(), "Foco · ciclo 1 de 4");

    advance(s, 25 * 60);
    QCOMPARE(s.phase(), FocusSession::Break);
    QVERIFY(!s.silencing());
    QCOMPARE(notice.last().first().toString(), "Pausa de 5 min");
    advance(s, 5 * 60);
    QCOMPARE(s.phase(), FocusSession::Work);
    QCOMPARE(s.cycle(), 2);
    QCOMPARE(notice.last().first().toString(), "Foco · ciclo 2 de 4");

    for (int i = 2; i < 4; ++i) {
        advance(s, 25 * 60);
        advance(s, 5 * 60);
    }
    QCOMPARE(s.cycle(), 4);
    advance(s, 25 * 60);
    QCOMPARE(s.phase(), FocusSession::LongBreak);
    QCOMPARE(notice.last().first().toString(), "Pausa longa de 15 min");
    advance(s, 15 * 60);
    QCOMPARE(s.phase(), FocusSession::Idle);
    QCOMPARE(notice.last().first().toString(), "Foco concluído");
    QCOMPARE(silence.count(), 8);   // liga e desliga a cada um dos 4 ciclos
}

void TestFocusSession::pauseAndCancel()
{
    FocusSession s(file(), clock());
    QSignalSpy notice(&s, &FocusSession::phaseChanged);
    s.start("25+5");
    advance(s, 60);
    s.pause();
    QVERIFY(!s.silencing());
    const qint64 left = s.remainingMs();
    advance(s, 3600);
    QCOMPARE(s.remainingMs(), left);
    QCOMPARE(s.phase(), FocusSession::Work);
    s.resume();
    QVERIFY(s.silencing());
    s.cancel();
    QCOMPARE(s.phase(), FocusSession::Idle);
    QVERIFY(!s.silencing());
    QCOMPARE(notice.count(), 0);
}

void TestFocusSession::sleepingThroughEndsFocus()
{
    FocusSession s(file(), clock());
    QSignalSpy notice(&s, &FocusSession::phaseChanged);
    s.start("25+5");
    advance(s, 25 * 60 + 61);   // o PC dormiu
    QCOMPARE(s.phase(), FocusSession::Idle);
    QCOMPARE(notice.count(), 0);
}

void TestFocusSession::survivesRestart()
{
    {
        FocusSession s(file(), clock());
        s.start("25+5");
        advance(s, 25 * 60);
        advance(s, 5 * 60);
    }
    m_now += 60'000;
    FocusSession again(file(), clock());
    QCOMPARE(again.phase(), FocusSession::Work);
    QCOMPARE(again.cycle(), 2);
    QCOMPARE(again.preset(), "25+5");
    QCOMPARE(again.remainingMs(), 24 * 60 * 1000LL);
    QVERIFY(again.silencing());
}

void TestFocusSession::expiredWhileClosed()
{
    {
        FocusSession s(file(), clock());
        s.start("25+5");
    }
    m_now += 26 * 60 * 1000;
    FocusSession again(file(), clock());
    QCOMPARE(again.phase(), FocusSession::Idle);
    QVERIFY(!QFile::exists(file()));
}

QTEST_GUILESS_MAIN(TestFocusSession)
#include "tst_focussession.moc"

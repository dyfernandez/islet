// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa quando a ilha abre, expande e recolhe. Os tempos são 20x mais curtos que os de verdade
// (1 s vira 50 ms), então cada teste espera pouco.
#include <QtTest>

#include "core/islandcoordinator.h"

namespace {
constexpr double kScale = 0.05;
constexpr int kSecond = 50;   // 1 s de verdade
}

class TestIslandCoordinator : public QObject
{
    Q_OBJECT

private slots:
    void startsClosed();
    // Início
    void openHomeCollapsesPlayerAndClosesBy5s();
    void homeWontOpenOverANoticeOrTimerAlert();
    void noticeClosesHome();
    void homeStaysOpenWhileMouseIsOver();
    void leavingHomeClosesAfterOneSecond();
    void edgeHoverOpensAfterQuarterSecond();
    void edgeQuickPassDoesNotOpen();
    void restCapsuleHoverOpensHome();
    void restCapsuleClickOpensHome();
    void toggleHome();
    void customTimerKeepsHomeOpenAndIsClosedWithIt();
    void homeSectionOpensOneAtATime();
    // Expandir e recolher
    void hoverExpandsAfterOneSecond();
    void quickPassDoesNotExpand();
    void hoverNeverExpandsOverTimerAlert();
    void leavingCollapsesAfterOneSecond();
    void returningCancelsCollapse();
    void clickTogglesExpanded();
    void clickDoesNothingOnHomeOrAlert();
    void collapseResetsVolumeAndHistory();
    void collapseWithReplyOpenAsksToCloseIt();
    void collapseWithNoticeDoesNotTouchReply();
    void collapseTimerRespectsOpenReply();
    // Espiar
    void newTrackPeeksFor4s();
    void sameTrackDoesNotPeekAgain();
    void peekYieldsToEverythingElse();
    void playerGoneCollapsesAndRearmsPeek();
    // Resto
    void historyShrinkingClosesTheList();
    void emptyHistoryWithoutPlayerCollapses();
    void timerFinishedClosesEverything();
    void replyClosedCollapsesSoon();
};

void TestIslandCoordinator::homeSectionOpensOneAtATime()
{
    IslandCoordinator c(nullptr, kScale);
    QSignalSpy closed(&c, &IslandCoordinator::customTimerClosed);
    c.openHome();
    QCOMPARE(c.homeSection(), QString());
    c.toggleHomeSection("timer");
    QCOMPARE(c.homeSection(), QStringLiteral("timer"));
    c.openCustomTimer();
    c.toggleHomeSection("focus");   // trocar de linha fecha o campo "outro"
    QCOMPARE(c.homeSection(), QStringLiteral("focus"));
    QVERIFY(!c.customTimerOpen());
    QCOMPARE(closed.count(), 1);
    c.toggleHomeSection("focus");
    QCOMPARE(c.homeSection(), QString());
    c.toggleHomeSection("timer");
    c.closeHome();
    QCOMPARE(c.homeSection(), QString());
}

static void hover(IslandCoordinator &c, bool in) { c.pillHoverChanged(in, false); }

void TestIslandCoordinator::startsClosed()
{
    IslandCoordinator c(nullptr, kScale);
    QVERIFY(!c.homeOpen() && !c.expanded() && !c.volumeMode() && !c.historyOpen() && !c.customTimerOpen());
}

void TestIslandCoordinator::openHomeCollapsesPlayerAndClosesBy5s()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    c.openHome();
    QVERIFY(c.homeOpen());
    QVERIFY(!c.expanded());
    QTest::qWait(3 * kSecond);
    QVERIFY(c.homeOpen());               // ainda não deu 5 s
    QTRY_VERIFY_WITH_TIMEOUT(!c.homeOpen(), 1000);
}

void TestIslandCoordinator::homeWontOpenOverANoticeOrTimerAlert()
{
    IslandCoordinator c(nullptr, kScale);
    c.setNotifying(true);
    c.openHome();
    QVERIFY(!c.homeOpen());
    c.setNotifying(false);
    c.setTimerAlert(true);
    c.openHome();
    QVERIFY(!c.homeOpen());
}

void TestIslandCoordinator::noticeClosesHome()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHome();
    c.setNotifying(true);
    QVERIFY(!c.homeOpen());
}

void TestIslandCoordinator::homeStaysOpenWhileMouseIsOver()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHome();
    hover(c, true);                       // o mouse chega e para o relógio
    QTest::qWait(8 * kSecond);
    QVERIFY(c.homeOpen());
    hover(c, false);
    QTRY_VERIFY_WITH_TIMEOUT(!c.homeOpen(), 1000);
}

void TestIslandCoordinator::leavingHomeClosesAfterOneSecond()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHome();
    hover(c, true);
    hover(c, false);
    QTest::qWait(kSecond / 2);
    QVERIFY(c.homeOpen());
    QTRY_VERIFY_WITH_TIMEOUT(!c.homeOpen(), 1000);
}

void TestIslandCoordinator::edgeHoverOpensAfterQuarterSecond()
{
    IslandCoordinator c(nullptr, kScale);
    c.edgeHoverChanged(true);
    QVERIFY(!c.homeOpen());
    QTRY_VERIFY_WITH_TIMEOUT(c.homeOpen(), 1000);
}

void TestIslandCoordinator::edgeQuickPassDoesNotOpen()
{
    IslandCoordinator c(nullptr, kScale);
    c.edgeHoverChanged(true);
    c.edgeHoverChanged(false);
    QTest::qWait(3 * kSecond);
    QVERIFY(!c.homeOpen());
}

void TestIslandCoordinator::restCapsuleHoverOpensHome()
{
    IslandCoordinator c(nullptr, kScale);
    c.pillHoverChanged(true, true);
    QTRY_VERIFY_WITH_TIMEOUT(c.homeOpen(), 1000);
    IslandCoordinator d(nullptr, kScale);
    d.pillHoverChanged(true, true);
    d.pillHoverChanged(false, true);
    QTest::qWait(3 * kSecond);
    QVERIFY(!d.homeOpen());
}

void TestIslandCoordinator::restCapsuleClickOpensHome()
{
    IslandCoordinator c(nullptr, kScale);
    c.pillClicked(true);
    QVERIFY(c.homeOpen());
}

void TestIslandCoordinator::toggleHome()
{
    IslandCoordinator c(nullptr, kScale);
    c.toggleHome();
    QVERIFY(c.homeOpen());
    c.toggleHome();
    QVERIFY(!c.homeOpen());
}

void TestIslandCoordinator::customTimerKeepsHomeOpenAndIsClosedWithIt()
{
    IslandCoordinator c(nullptr, kScale);
    QSignalSpy closed(&c, &IslandCoordinator::customTimerClosed);
    c.openHome();
    c.openCustomTimer();
    QTest::qWait(8 * kSecond);            // passou dos 5 s, mas está digitando
    QVERIFY(c.homeOpen());
    c.closeHome();
    QVERIFY(!c.customTimerOpen());
    QCOMPARE(closed.count(), 1);          // devolveu o teclado
}

void TestIslandCoordinator::hoverExpandsAfterOneSecond()
{
    IslandCoordinator c(nullptr, kScale);
    hover(c, true);
    QTest::qWait(kSecond / 2);
    QVERIFY(!c.expanded());
    QTRY_VERIFY_WITH_TIMEOUT(c.expanded(), 1000);
}

void TestIslandCoordinator::quickPassDoesNotExpand()
{
    IslandCoordinator c(nullptr, kScale);
    hover(c, true);
    hover(c, false);
    QTest::qWait(3 * kSecond);
    QVERIFY(!c.expanded());
}

void TestIslandCoordinator::hoverNeverExpandsOverTimerAlert()
{
    IslandCoordinator c(nullptr, kScale);
    c.setTimerAlert(true);
    hover(c, true);
    QTest::qWait(3 * kSecond);
    QVERIFY(!c.expanded());
}

void TestIslandCoordinator::leavingCollapsesAfterOneSecond()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    hover(c, true);
    hover(c, false);
    QTest::qWait(kSecond / 2);
    QVERIFY(c.expanded());
    QTRY_VERIFY_WITH_TIMEOUT(!c.expanded(), 1000);
}

void TestIslandCoordinator::returningCancelsCollapse()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    hover(c, true);
    hover(c, false);
    hover(c, true);                       // voltou antes de recolher
    QTest::qWait(3 * kSecond);
    QVERIFY(c.expanded());
}

void TestIslandCoordinator::clickTogglesExpanded()
{
    IslandCoordinator c(nullptr, kScale);
    c.pillClicked(false);
    QVERIFY(c.expanded());
    c.pillClicked(false);
    QVERIFY(!c.expanded());
}

void TestIslandCoordinator::clickDoesNothingOnHomeOrAlert()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHome();
    c.pillClicked(false);
    QVERIFY(!c.expanded());
    c.closeHome();
    c.setTimerAlert(true);
    c.pillClicked(false);
    QVERIFY(!c.expanded());
}

void TestIslandCoordinator::collapseResetsVolumeAndHistory()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    c.toggleVolumeMode();
    c.openHistory();
    QVERIFY(c.volumeMode() && c.historyOpen());
    c.setExpanded(false);
    QVERIFY(!c.volumeMode() && !c.historyOpen());
}

void TestIslandCoordinator::collapseWithReplyOpenAsksToCloseIt()
{
    IslandCoordinator c(nullptr, kScale);
    QSignalSpy spy(&c, &IslandCoordinator::replyCloseRequested);
    c.setExpanded(true);
    c.setReplyActive(true);
    c.setExpanded(false);
    QCOMPARE(spy.count(), 1);
}

void TestIslandCoordinator::collapseWithNoticeDoesNotTouchReply()
{
    IslandCoordinator c(nullptr, kScale);
    QSignalSpy spy(&c, &IslandCoordinator::replyCloseRequested);
    c.setExpanded(true);
    c.setNotifying(true);
    c.setReplyActive(true);
    c.setExpanded(false);
    QCOMPARE(spy.count(), 0);
}

void TestIslandCoordinator::collapseTimerRespectsOpenReply()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    hover(c, true);
    hover(c, false);
    c.setReplyActive(true);               // abriu a resposta enquanto o tempo corria
    QTest::qWait(3 * kSecond);
    QVERIFY(c.expanded());
}

void TestIslandCoordinator::newTrackPeeksFor4s()
{
    IslandCoordinator c(nullptr, kScale);
    c.playerChanged(true, "Faixa 1");
    QVERIFY(c.expanded());
    QTest::qWait(2 * kSecond);
    QVERIFY(c.expanded());                // 2 s: ainda espiando
    QTRY_VERIFY_WITH_TIMEOUT(!c.expanded(), 1000);   // passou dos 4 s
}

void TestIslandCoordinator::sameTrackDoesNotPeekAgain()
{
    IslandCoordinator c(nullptr, kScale);
    c.playerChanged(true, "Faixa 1");
    c.setExpanded(false);
    c.playerChanged(true, "Faixa 1");     // o progresso mexeu, a faixa é a mesma
    QVERIFY(!c.expanded());
    c.playerChanged(true, "Faixa 2");
    QVERIFY(c.expanded());
}

void TestIslandCoordinator::peekYieldsToEverythingElse()
{
    {
        IslandCoordinator c(nullptr, kScale);
        c.setNotifying(true);
        c.playerChanged(true, "A");
        QVERIFY(!c.expanded());
    }
    {
        IslandCoordinator c(nullptr, kScale);
        c.openHome();
        c.playerChanged(true, "A");
        QVERIFY(!c.expanded());
    }
    {
        IslandCoordinator c(nullptr, kScale);
        c.setTimerAlert(true);
        c.playerChanged(true, "A");
        QVERIFY(!c.expanded());
    }
    {
        IslandCoordinator c(nullptr, kScale);
        c.setReplyActive(true);
        c.playerChanged(true, "A");
        QVERIFY(!c.expanded());
    }
}

void TestIslandCoordinator::playerGoneCollapsesAndRearmsPeek()
{
    IslandCoordinator c(nullptr, kScale);
    c.playerChanged(true, "A");
    QVERIFY(c.expanded());
    c.playerChanged(false, "");
    QVERIFY(!c.expanded());
    c.playerChanged(true, "A");           // a mesma faixa volta: espia de novo
    QVERIFY(c.expanded());
}

void TestIslandCoordinator::historyShrinkingClosesTheList()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHistory();
    c.historyCountChanged(3, true);
    QVERIFY(c.historyOpen());
    c.historyCountChanged(1, true);
    QVERIFY(!c.historyOpen());
}

void TestIslandCoordinator::emptyHistoryWithoutPlayerCollapses()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    c.historyCountChanged(0, true);       // tem player: a ilha continua
    QVERIFY(c.expanded());
    c.historyCountChanged(0, false);
    QVERIFY(!c.expanded());
}

void TestIslandCoordinator::timerFinishedClosesEverything()
{
    IslandCoordinator c(nullptr, kScale);
    c.openHome();
    c.openCustomTimer();
    c.timerFinished();
    QVERIFY(!c.homeOpen() && !c.customTimerOpen() && !c.expanded());
}

void TestIslandCoordinator::replyClosedCollapsesSoon()
{
    IslandCoordinator c(nullptr, kScale);
    c.setExpanded(true);
    c.replyClosed();
    QTRY_VERIFY_WITH_TIMEOUT(!c.expanded(), 1000);
    IslandCoordinator d(nullptr, kScale);
    d.setExpanded(true);
    d.setNotifying(true);                 // com aviso na tela quem recolhe é o aviso
    d.replyClosed();
    QTest::qWait(3 * kSecond);
    QVERIFY(d.expanded());
}

QTEST_MAIN(TestIslandCoordinator)
#include "tst_islandcoordinator.moc"

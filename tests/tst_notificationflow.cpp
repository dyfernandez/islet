// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o fluxo dos avisos: um por vez, fila por prioridade, tempo na tela e chamadas.
#include <QtTest>

#include "core/notificationflow.h"

namespace {
QVariantMap note(const QString &title, const QString &body = {}, const QString &kind = {}, const QString &phoneId = {})
{
    QVariantMap m{{"app", "App"}, {"title", title}, {"body", body}, {"phoneId", phoneId}};
    if (!kind.isEmpty())
        m.insert("kind", kind);
    m.insert("reply", QVariant::fromValue(nullptr));
    return m;
}
QString currentTitle(const NotificationFlow &f) { return f.current().toMap().value("title").toString(); }
}

class TestNotificationFlow : public QObject
{
    Q_OBJECT

private slots:
    void durationShortAndLong();
    void startsEmpty();
    void firstOpensRightAway();
    void secondWaitsAndOpensAfterDismiss();
    void queueFollowsPriority();
    void callJumpsTheLineAndPushesCurrentBack();
    void endCallOnlyDismissesACall();
    void phoneRemovalDropsQueuedAndOptionallyCurrent();
    void hoverKeepsItButNotForCalls();
    void replyingAlwaysKeepsIt();
    void emptiedQueueDuringPauseIsSafe();
    void replaceCurrentKeepsOneOnScreen();
};

void TestNotificationFlow::durationShortAndLong()
{
    QCOMPARE(NotificationFlow::showDurationMs("oi", "curto"), 5000);
    QCOMPARE(NotificationFlow::showDurationMs(QString(60, 'a'), QString()), 5000);   // 60 ainda é curto
    QCOMPARE(NotificationFlow::showDurationMs(QString(61, 'a'), QString()), 5040);
    QCOMPARE(NotificationFlow::showDurationMs(QString(500, 'a'), QString()), 9000);  // teto: +4 s
}

void TestNotificationFlow::startsEmpty()
{
    NotificationFlow flow;
    QVERIFY(!flow.notifying());
    QVERIFY(flow.current().isNull() || flow.current().metaType() == QMetaType::fromType<std::nullptr_t>());
}

void TestNotificationFlow::firstOpensRightAway()
{
    NotificationFlow flow;
    QSignalSpy changed(&flow, &NotificationFlow::currentChanged);
    flow.offer(note("a"));
    QVERIFY(flow.notifying());
    QCOMPARE(currentTitle(flow), QStringLiteral("a"));
    QCOMPARE(changed.count(), 1);
}

void TestNotificationFlow::secondWaitsAndOpensAfterDismiss()
{
    NotificationFlow flow(nullptr, 10);
    flow.offer(note("a"));
    flow.offer(note("b"));
    QCOMPARE(currentTitle(flow), QStringLiteral("a"));
    QCOMPARE(flow.waitingCount(), 1);
    flow.dismiss();
    QVERIFY(!flow.notifying());   // a pílula encolhe um instante antes da próxima
    QTRY_VERIFY_WITH_TIMEOUT(flow.notifying(), 1000);
    QCOMPARE(currentTitle(flow), QStringLiteral("b"));
}

void TestNotificationFlow::queueFollowsPriority()
{
    NotificationFlow flow(nullptr, 5);
    flow.offer(note("tela"));
    flow.offer(note("comum"));
    flow.offer(note("perdida", "", "missed"));   // prioridade 4 passa na frente da comum
    flow.dismiss();
    QTRY_VERIFY_WITH_TIMEOUT(flow.notifying(), 1000);
    QCOMPARE(currentTitle(flow), QStringLiteral("perdida"));
}

void TestNotificationFlow::callJumpsTheLineAndPushesCurrentBack()
{
    NotificationFlow flow(nullptr, 5);
    flow.offer(note("msg"));
    flow.showCall(note("Mãe", "", "call"));
    QCOMPARE(currentTitle(flow), QStringLiteral("Mãe"));
    QCOMPARE(flow.waitingCount(), 1);   // a mensagem voltou para a fila
    flow.endCall();
    QTRY_VERIFY_WITH_TIMEOUT(flow.notifying(), 1000);
    QCOMPARE(currentTitle(flow), QStringLiteral("msg"));
}

void TestNotificationFlow::endCallOnlyDismissesACall()
{
    NotificationFlow flow;
    flow.offer(note("msg"));
    flow.endCall();                    // não é chamada: continua
    QVERIFY(flow.notifying());
    flow.dismiss();
    flow.endCall();                    // nada na tela: não quebra
    QVERIFY(!flow.notifying());
}

void TestNotificationFlow::phoneRemovalDropsQueuedAndOptionallyCurrent()
{
    NotificationFlow flow;
    flow.offer(note("a", "", "", "s24/1"));
    flow.offer(note("b", "", "", "s24/2"));
    flow.removeByPhoneId("s24/2", true);    // só estava na fila
    QCOMPARE(flow.waitingCount(), 0);
    QVERIFY(flow.notifying());
    flow.removeByPhoneId("s24/1", false);   // na tela, mas a resposta está aberta: fica
    QVERIFY(flow.notifying());
    flow.removeByPhoneId("s24/1", true);
    QVERIFY(!flow.notifying());
}

void TestNotificationFlow::hoverKeepsItButNotForCalls()
{
    NotificationFlow flow;
    flow.setHovering(true);
    flow.offer(note("a"));
    QMetaObject::invokeMethod(&flow, "rearm", Q_ARG(int, 30));
    QTest::qWait(150);
    QVERIFY(flow.notifying());          // mouse em cima: continua lendo
    flow.setHovering(false);
    QTRY_VERIFY_WITH_TIMEOUT(!flow.notifying(), 1000);

    flow.setHovering(true);
    flow.showCall(note("Mãe", "", "call"));
    flow.rearm(30);
    QTRY_VERIFY_WITH_TIMEOUT(!flow.notifying(), 1000);   // chamada não espera o mouse
}

void TestNotificationFlow::replyingAlwaysKeepsIt()
{
    NotificationFlow flow;
    flow.setReplying(true);
    flow.showCall(note("Mãe", "", "call"));
    flow.rearm(30);
    QTest::qWait(150);
    QVERIFY(flow.notifying());
    flow.setReplying(false);
    QTRY_VERIFY_WITH_TIMEOUT(!flow.notifying(), 1000);
}

void TestNotificationFlow::emptiedQueueDuringPauseIsSafe()
{
    NotificationFlow flow(nullptr, 30);
    flow.offer(note("a"));
    flow.offer(note("b", "", "", "s24/2"));
    flow.dismiss();
    flow.removeByPhoneId("s24/2", false);   // o celular limpou enquanto a pílula encolhia
    QTest::qWait(120);
    QVERIFY(!flow.notifying());
}

void TestNotificationFlow::replaceCurrentKeepsOneOnScreen()
{
    NotificationFlow flow;
    flow.replaceCurrent(note("x"));         // nada na tela: não abre
    QVERIFY(!flow.notifying());
    flow.offer(note("a", "texto"));
    flow.replaceCurrent(note("a", "texto", "", "s24/1"));
    QCOMPARE(flow.current().toMap().value("phoneId").toString(), QStringLiteral("s24/1"));
    QCOMPARE(flow.waitingCount(), 0);
}

QTEST_MAIN(TestNotificationFlow)
#include "tst_notificationflow.moc"

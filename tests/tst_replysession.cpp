// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a resposta a uma mensagem: abrir, enviar, fechar sozinha e clicar fora.
// Os tempos são curtos de propósito, para o teste não esperar 60 s de verdade.
#include <QtTest>

#include "core/replysession.h"

namespace {
QVariantMap message(bool canReply = true)
{
    QVariantMap m{{"app", "WhatsApp"}, {"title", "Ana"}, {"body", "Vamos almoçar?"}};
    if (canReply)
        m.insert("reply", QVariantMap{{"device", "s24"}, {"id", "7"}});
    else
        m.insert("reply", QVariant::fromValue(nullptr));
    return m;
}
}

class TestReplySession : public QObject
{
    Q_OBJECT

private slots:
    void startsClosed();
    void openAndClose();
    void openAsksForTheKeyboardThenFocus();
    void sendEmitsTrimmedTextAndShowsSent();
    void sentClosesByItself();
    void rejectsEmptyAndUnrepliable();
    void idleClosesByItself();
    void typingKeepsItOpen();
    void clickOutsideClosesOnlyAfterHavingFocus();
    void closeIsIdempotent();
};

void TestReplySession::startsClosed()
{
    ReplySession session;
    QVERIFY(!session.active());
    QVERIFY(!session.sent());
    QVERIFY(session.target().isEmpty());
}

void TestReplySession::openAndClose()
{
    ReplySession session;
    QSignalSpy targetSpy(&session, &ReplySession::targetChanged);
    session.open(message(), false);
    QVERIFY(session.active());
    QCOMPARE(session.target().value("title").toString(), QStringLiteral("Ana"));
    session.close();
    QVERIFY(!session.active());
    QVERIFY(session.target().isEmpty());
    QCOMPARE(targetSpy.count(), 2);
}

void TestReplySession::openAsksForTheKeyboardThenFocus()
{
    ReplySession session(nullptr, 20, 60000, 1100);
    QSignalSpy opened(&session, &ReplySession::opened);
    QSignalSpy focus(&session, &ReplySession::focusRequested);
    session.open(message(), false);
    QCOMPARE(opened.count(), 1);   // na hora: parar de recolher e pedir o teclado
    QCOMPARE(focus.count(), 0);    // o foco do campo vem um instante depois
    QTRY_COMPARE_WITH_TIMEOUT(focus.count(), 1, 1000);
}

void TestReplySession::sendEmitsTrimmedTextAndShowsSent()
{
    ReplySession session(nullptr, 20, 60000, 5000);
    QSignalSpy send(&session, &ReplySession::sendRequested);
    session.open(message(), true);
    QVERIFY(session.send(QStringLiteral("  já te respondo  ")));
    QCOMPARE(send.count(), 1);
    QCOMPARE(send.first().at(0).toString(), QStringLiteral("s24"));
    QCOMPARE(send.first().at(1).toString(), QStringLiteral("7"));
    QCOMPARE(send.first().at(2).toString(), QStringLiteral("já te respondo"));
    QVERIFY(session.sent());
    QVERIFY(session.active());   // ainda aberta, mostrando "Enviado"
}

void TestReplySession::sentClosesByItself()
{
    ReplySession session(nullptr, 20, 60000, 30);
    QSignalSpy closed(&session, &ReplySession::closed);
    session.open(message(), true);
    session.send(QStringLiteral("oi"));
    QTRY_COMPARE_WITH_TIMEOUT(closed.count(), 1, 1000);
    QVERIFY(!session.active());
    QVERIFY(!session.sent());
}

void TestReplySession::rejectsEmptyAndUnrepliable()
{
    ReplySession session;
    QSignalSpy send(&session, &ReplySession::sendRequested);
    QVERIFY(!session.send(QStringLiteral("oi")));            // nada aberto
    session.open(message(), true);
    QVERIFY(!session.send(QStringLiteral("   ")));           // vazio
    QVERIFY(!session.send(QString()));
    session.close();
    session.open(message(false), true);                       // mensagem que não aceita resposta
    QVERIFY(!session.send(QStringLiteral("oi")));
    QCOMPARE(send.count(), 0);
    QVERIFY(!session.sent());
}

void TestReplySession::idleClosesByItself()
{
    ReplySession session(nullptr, 10, 60, 1100);   // foco em 10 ms, ocioso em 60 ms depois
    QSignalSpy closed(&session, &ReplySession::closed);
    session.open(message(), true);
    QTRY_COMPARE_WITH_TIMEOUT(closed.count(), 1, 2000);
    QVERIFY(!session.active());
}

void TestReplySession::typingKeepsItOpen()
{
    ReplySession session(nullptr, 10, 150, 1100);
    QSignalSpy closed(&session, &ReplySession::closed);
    session.open(message(), true);
    QTest::qWait(60);   // o foco já foi pedido; a contagem de 150 ms está rodando
    for (int i = 0; i < 4; ++i) {
        QTest::qWait(80);
        session.touch();   // digitou: recomeça a contagem
    }
    QCOMPARE(closed.count(), 0);   // 320 ms depois, mas sempre dentro dos 150 ms de cada tecla
    QTRY_COMPARE_WITH_TIMEOUT(closed.count(), 1, 1000);   // parou de digitar: fecha
}

void TestReplySession::clickOutsideClosesOnlyAfterHavingFocus()
{
    {
        ReplySession session;
        session.open(message(), false);        // a ilha ainda não tinha o foco
        session.windowActiveChanged(false);    // perdeu algo que nunca teve: ignora
        QVERIFY(session.active());
        session.windowActiveChanged(true);     // ganhou o foco
        session.windowActiveChanged(false);    // clicou fora: fecha
        QVERIFY(!session.active());
    }
    {
        ReplySession session;
        session.open(message(), true);         // já abriu com o foco
        session.windowActiveChanged(false);
        QVERIFY(!session.active());
    }
}

void TestReplySession::closeIsIdempotent()
{
    ReplySession session;
    QSignalSpy closed(&session, &ReplySession::closed);
    session.close();               // nada aberto: não faz nada
    QCOMPARE(closed.count(), 0);
    session.open(message(), true);
    session.close();
    session.close();
    QCOMPARE(closed.count(), 1);
}

QTEST_MAIN(TestReplySession)
#include "tst_replysession.moc"

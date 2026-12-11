// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a fila de espera dos avisos: ordem por prioridade, limite e a ponte com o QML.
#include <QtTest>

#include "core/priorityqueue.h"

namespace {
Notification make(const QString &title, const QString &kind = {}, bool reply = false, bool critical = false,
                  const QString &phoneId = {})
{
    Notification n;
    n.title = title;
    n.kind = kind;
    n.hasReply = reply;
    n.critical = critical;
    n.phoneId = phoneId;
    return n;
}

QStringList drain(PriorityQueue &queue)
{
    QStringList titles;
    while (!queue.isEmpty())
        titles << queue.takeFirst().title;
    return titles;
}
}

class TestPriorityQueue : public QObject
{
    Q_OBJECT

private slots:
    void priorities_data();
    void priorities();
    void higherGoesFirst();
    void sameLevelKeepsArrivalOrder();
    void fullQueueDropsLowestAndNewest();
    void fullQueueKeepsHighPriorityNewcomer();
    void takeFromEmpty();
    void removeByPhoneId();
    void changedSignal();
    void variantMapRoundTrip();
    void variantMapWithNullReply();
    void batteryLevelTravels();
};

void TestPriorityQueue::priorities_data()
{
    QTest::addColumn<QString>("kind");
    QTest::addColumn<bool>("reply");
    QTest::addColumn<bool>("critical");
    QTest::addColumn<int>("expected");

    QTest::newRow("comum") << "" << false << false << 2;
    QTest::newRow("crítica") << "" << false << true << 3;
    QTest::newRow("bateria baixa") << "battery" << false << false << 3;
    QTest::newRow("dá para responder") << "" << true << false << 4;
    QTest::newRow("chamada perdida") << "missed" << false << false << 4;
    QTest::newRow("chamada tocando") << "call" << false << false << 5;
    QTest::newRow("chamada vence resposta") << "call" << true << false << 5;
}

void TestPriorityQueue::priorities()
{
    QFETCH(QString, kind);
    QFETCH(bool, reply);
    QFETCH(bool, critical);
    QFETCH(int, expected);
    QCOMPARE(make("x", kind, reply, critical).priority(), expected);
}

void TestPriorityQueue::higherGoesFirst()
{
    PriorityQueue queue;
    queue.enqueue(make("comum"));
    queue.enqueue(make("bateria", "battery"));
    queue.enqueue(make("mensagem", "", true));
    queue.enqueue(make("chamada", "call"));
    QCOMPARE(drain(queue), QStringList({"chamada", "mensagem", "bateria", "comum"}));
}

void TestPriorityQueue::sameLevelKeepsArrivalOrder()
{
    PriorityQueue queue;
    queue.enqueue(make("a"));
    queue.enqueue(make("b"));
    queue.enqueue(make("c"));
    QCOMPARE(drain(queue), QStringList({"a", "b", "c"}));
}

void TestPriorityQueue::fullQueueDropsLowestAndNewest()
{
    PriorityQueue queue(nullptr, 3);
    queue.enqueue(make("a"));
    queue.enqueue(make("b"));
    queue.enqueue(make("c"));
    queue.enqueue(make("d"));   // cheia, todas comuns: sai a mais nova (a própria d)
    QCOMPARE(drain(queue), QStringList({"a", "b", "c"}));
}

void TestPriorityQueue::fullQueueKeepsHighPriorityNewcomer()
{
    PriorityQueue queue(nullptr, 3);
    queue.enqueue(make("a"));
    queue.enqueue(make("b"));
    queue.enqueue(make("c"));
    queue.enqueue(make("chamada", "call"));   // cheia: entra na frente e sai a última comum
    QCOMPARE(drain(queue), QStringList({"chamada", "a", "b"}));
}

void TestPriorityQueue::takeFromEmpty()
{
    PriorityQueue queue;
    QVERIFY(queue.isEmpty());
    const Notification n = queue.takeFirst();
    QVERIFY(n.title.isEmpty());
    QVERIFY(queue.isEmpty());
}

void TestPriorityQueue::removeByPhoneId()
{
    PriorityQueue queue;
    queue.enqueue(make("a", "", false, false, "s24/1"));
    queue.enqueue(make("b", "", false, false, "s24/2"));
    queue.enqueue(make("pc"));   // sem phoneId: nunca casa
    queue.removeByPhoneId("s24/1");
    QCOMPARE(drain(queue), QStringList({"b", "pc"}));
}

void TestPriorityQueue::changedSignal()
{
    PriorityQueue queue;
    QSignalSpy spy(&queue, &PriorityQueue::changed);
    queue.enqueue(make("a"));
    QCOMPARE(spy.count(), 1);
    queue.removeByPhoneId("nao-existe");   // nada saiu: não avisa
    QCOMPARE(spy.count(), 1);
    queue.takeFirst();
    QCOMPARE(spy.count(), 2);
}

void TestPriorityQueue::variantMapRoundTrip()
{
    // Do jeito que o QML manda: objeto solto com a resposta aninhada.
    const QVariantMap in{{"app", "WhatsApp"}, {"title", "Ana"}, {"body", "oi"}, {"kind", ""}, {"critical", false},
                         {"phoneId", "s24/7"}, {"time", qint64(1797000000123)},
                         {"reply", QVariantMap{{"device", "s24"}, {"id", "7"}}}};
    PriorityQueue queue;
    queue.enqueue(in);
    QCOMPARE(queue.size(), 1);
    const QVariantMap out = queue.takeFirstMap();
    QCOMPARE(out.value("title").toString(), QStringLiteral("Ana"));
    QCOMPARE(out.value("phoneId").toString(), QStringLiteral("s24/7"));
    QCOMPARE(out.value("time").toLongLong(), qint64(1797000000123));
    QCOMPARE(out.value("reply").toMap().value("device").toString(), QStringLiteral("s24"));
    QCOMPARE(out.value("reply").toMap().value("id").toString(), QStringLiteral("7"));
}

void TestPriorityQueue::variantMapWithNullReply()
{
    // `reply: null` no JavaScript chega como QVariant nulo; sem resposta, prioridade comum.
    const QVariantMap in{{"title", "PC"}, {"reply", QVariant::fromValue(nullptr)}};
    QVERIFY(!Notification::fromVariantMap(in).hasReply);
    QCOMPARE(Notification::fromVariantMap(in).priority(), 2);
    // E ao voltar para o QML a resposta continua sendo null (não um objeto vazio).
    const QVariant back = Notification::fromVariantMap(in).toVariantMap().value("reply");
    QVERIFY(back.typeId() == QMetaType::Nullptr);
}

void TestPriorityQueue::batteryLevelTravels()
{
    // O nível da bateria vai e volta pelo mapa (o QML pinta o aviso de laranja ou vermelho);
    // nos avisos comuns fica em -1.
    const QVariantMap battery{{"title", "Bateria baixa"}, {"kind", "battery"}, {"level", 10}};
    QCOMPARE(Notification::fromVariantMap(battery).level, 10);
    QCOMPARE(Notification::fromVariantMap(battery).toVariantMap().value("level").toInt(), 10);
    QCOMPARE(Notification::fromVariantMap({{"title", "Oi"}}).level, -1);
}

QTEST_MAIN(TestPriorityQueue)
#include "tst_priorityqueue.moc"

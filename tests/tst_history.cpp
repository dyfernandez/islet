// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o histórico de avisos: limite, expiração e a regra de não repetir o mesmo aviso.
#include <QtTest>

#include "core/history.h"

namespace {
constexpr qint64 kT0 = 1'800'000'000'000;   // um "agora" qualquer

Notification make(const QString &title, const QString &body, qint64 time, const QString &phoneId = {})
{
    Notification n;
    n.title = title;
    n.body = body;
    n.time = time;
    n.phoneId = phoneId;
    return n;
}

QStringList titles(const History &history)
{
    QStringList list;
    for (const Notification &n : history.entries())
        list << n.title;
    return list;
}
}

class TestHistory : public QObject
{
    Q_OBJECT

private slots:
    void removesTheSnoozedOne();
    void reminderAlwaysComesBack();
    void newestFirst();
    void keepsOnlyFive();
    void prunesAfterThirtyMinutes();
    void duplicateFromPcIsIgnored();
    void duplicateAfterEightSecondsIsKept();
    void samePhoneNotificationUnchanged();
    void phoneNotificationWithNewTextReplacesOld();
    void phoneJoinsRecentPcCopy();
    void phoneDoesNotJoinOldPcCopy();
    void removeAtAndByPhoneId();
    void variantMapBridge();
    void changedSignal();
};

void TestHistory::newestFirst()
{
    qint64 now = kT0;
    History history([&] { return now; });
    QCOMPARE(history.add(make("a", "1", kT0)), History::Added);
    QCOMPARE(history.add(make("b", "2", kT0 + 100)), History::Added);
    QCOMPARE(titles(history), QStringList({"b", "a"}));
}

void TestHistory::keepsOnlyFive()
{
    qint64 now = kT0;
    History history([&] { return now; });
    for (int i = 1; i <= 7; ++i)
        history.add(make(QString::number(i), "x", kT0 + i * 10000));   // textos diferentes não se juntam
    QCOMPARE(history.count(), 5);
    QCOMPARE(titles(history), QStringList({"7", "6", "5", "4", "3"}));
}

void TestHistory::prunesAfterThirtyMinutes()
{
    qint64 now = kT0;
    History history([&] { return now; });
    history.add(make("velha", "x", kT0));
    history.add(make("nova", "y", kT0 + 20 * 60 * 1000));
    now = kT0 + 31 * 60 * 1000;   // a velha passou de 30 min, a nova não
    history.prune();
    QCOMPARE(titles(history), QStringList({"nova"}));
}

void TestHistory::duplicateFromPcIsIgnored()
{
    History history;
    QCOMPARE(history.add(make("Oi", "texto", kT0)), History::Added);
    QCOMPARE(history.add(make("Oi", "texto", kT0 + 3000)), History::Duplicate);
    QCOMPARE(history.count(), 1);
}

void TestHistory::duplicateAfterEightSecondsIsKept()
{
    History history;
    history.add(make("Oi", "texto", kT0));
    QCOMPARE(history.add(make("Oi", "texto", kT0 + 8000)), History::Added);   // 8 s cravados já não é "agora"
    QCOMPARE(history.count(), 2);
}

void TestHistory::samePhoneNotificationUnchanged()
{
    History history;
    Notification first = make("Ana", "oi", kT0, "s24/1");
    history.add(first);
    Notification again = make("Ana", "oi", kT0 + 60000, "s24/1");
    again.hasReply = true;
    again.replyDevice = "s24";
    again.replyId = "1";
    QCOMPARE(history.add(again), History::Unchanged);
    QCOMPARE(history.count(), 1);
    QVERIFY(history.entries().first().hasReply);          // a resposta passou a valer
    QCOMPARE(history.entries().first().time, kT0);        // e a hora de chegada continua a primeira
}

void TestHistory::phoneNotificationWithNewTextReplacesOld()
{
    History history;
    history.add(make("Ana", "oi", kT0, "s24/1"));
    QCOMPARE(history.add(make("Ana", "tudo bem?", kT0 + 60000, "s24/1")), History::Added);
    QCOMPARE(history.count(), 1);
    QCOMPARE(history.entries().first().body, QStringLiteral("tudo bem?"));
}

void TestHistory::phoneJoinsRecentPcCopy()
{
    History history;
    history.add(make("Ana", "oi", kT0));                                     // chegou pelo navegador
    QCOMPARE(history.add(make("Ana", "oi", kT0 + 2000, "s24/1")), History::Merged);   // e pelo celular
    QCOMPARE(history.count(), 1);
    QCOMPARE(history.entries().first().phoneId, QStringLiteral("s24/1"));   // vale a cópia do celular
}

void TestHistory::phoneDoesNotJoinOldPcCopy()
{
    History history;
    history.add(make("Ana", "oi", kT0));
    QCOMPARE(history.add(make("Ana", "oi", kT0 + 20000, "s24/1")), History::Added);
    QCOMPARE(history.count(), 2);
}

void TestHistory::removeAtAndByPhoneId()
{
    History history;
    history.add(make("a", "1", kT0, "s24/1"));
    history.add(make("b", "2", kT0 + 10000));
    history.add(make("c", "3", kT0 + 20000, "s24/3"));
    history.removeAt(7);                 // fora da lista: nada acontece
    QCOMPARE(history.count(), 3);
    history.removeAt(1);                 // "b"
    QCOMPARE(titles(history), QStringList({"c", "a"}));
    history.removeByPhoneId("s24/1");
    QCOMPARE(titles(history), QStringList({"c"}));
}

void TestHistory::variantMapBridge()
{
    History history;
    const QVariantMap in{{"app", "Chat"}, {"title", "Ana"}, {"body", "oi"}, {"time", kT0}, {"phoneId", ""},
                         {"reply", QVariant::fromValue(nullptr)}};
    QCOMPARE(history.push(in), int(History::Added));
    const QVariantList items = history.items();
    QCOMPARE(items.size(), 1);
    QCOMPARE(items.first().toMap().value("title").toString(), QStringLiteral("Ana"));
    QCOMPARE(history.push(in), int(History::Duplicate));
}

void TestHistory::changedSignal()
{
    History history;
    QSignalSpy spy(&history, &History::changed);
    history.add(make("a", "1", kT0));
    QCOMPARE(spy.count(), 1);
    history.add(make("a", "1", kT0 + 1));   // duplicata: nada muda, não avisa
    QCOMPARE(spy.count(), 1);
    history.removeAt(0);
    QCOMPARE(spy.count(), 2);
}

void TestHistory::removesTheSnoozedOne()
{
    History history;
    history.push(QVariantMap{{"title", "a"}, {"body", "1"}, {"time", QDateTime::currentMSecsSinceEpoch()}});
    history.push(QVariantMap{{"title", "b"}, {"body", "2"}, {"time", QDateTime::currentMSecsSinceEpoch()}});
    history.remove(QVariantMap{{"title", "a"}, {"body", "1"}});
    QCOMPARE(history.count(), 1);
    QCOMPARE(history.items().first().toMap().value("title").toString(), "b");
}

void TestHistory::reminderAlwaysComesBack()
{
    History history;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const QVariantMap note{{"title", "Ana"}, {"body", "oi"}, {"phoneId", "d/1"}, {"time", now}};
    history.push(note);   // o celular repostou enquanto estava adiada
    QCOMPARE(history.push(note), History::Unchanged);
    QCOMPARE(history.remind(note), History::Added);
    QCOMPARE(history.count(), 1);
}

QTEST_MAIN(TestHistory)
#include "tst_history.moc"

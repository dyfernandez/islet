// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o adiar: a notificação volta em 1 h, com um relógio de mentira.
#include <QtTest>

#include "core/snoozebox.h"

class TestSnoozeBox : public QObject
{
    Q_OBJECT

private slots:
    void init() { m_now = 1000; }
    void comesBackOnceAfterAnHour();
    void keepsOrderAndLimit();
    void phoneDismissalCancels();
    void newerMessageReplacesTheSnoozed();

private:
    std::function<qint64()> clock() { return [this] { return m_now; }; }
    static QVariantMap note(const QString &title, const QString &phoneId = {})
    {
        return {{"title", title}, {"phoneId", phoneId}};
    }
    qint64 m_now = 0;
};

void TestSnoozeBox::comesBackOnceAfterAnHour()
{
    SnoozeBox box(clock());
    QSignalSpy due(&box, &SnoozeBox::due);
    QVERIFY(box.add(note("a")));
    m_now += SnoozeBox::kDelayMs - 1;
    box.onTick();
    QCOMPARE(due.count(), 0);
    m_now += 1;
    box.onTick();
    box.onTick();
    QCOMPARE(due.count(), 1);
    QCOMPARE(due.first().first().toMap().value("title").toString(), "a");
}

void TestSnoozeBox::keepsOrderAndLimit()
{
    SnoozeBox box(clock());
    QSignalSpy due(&box, &SnoozeBox::due);
    for (int i = 0; i < SnoozeBox::kMax; ++i)
        QVERIFY(box.add(note(QString::number(i))));
    QVERIFY(!box.add(note("demais")));
    m_now += SnoozeBox::kDelayMs;
    box.onTick();
    QCOMPARE(due.count(), 10);
    QCOMPARE(due.first().first().toMap().value("title").toString(), "0");
    QCOMPARE(due.last().first().toMap().value("title").toString(), "9");
}

void TestSnoozeBox::phoneDismissalCancels()
{
    SnoozeBox box(clock());
    QSignalSpy due(&box, &SnoozeBox::due);
    box.add(note("celular", "d/1"));
    box.add(note("pc"));
    box.removeByPhoneId("d/1");
    box.removeByPhoneId(QString());   // id vazio não apaga os do PC
    m_now += SnoozeBox::kDelayMs;
    box.onTick();
    QCOMPARE(due.count(), 1);
    QCOMPARE(due.first().first().toMap().value("title").toString(), "pc");
}

void TestSnoozeBox::newerMessageReplacesTheSnoozed()
{
    SnoozeBox box(clock());
    QSignalSpy due(&box, &SnoozeBox::due);
    const QVariantMap old{{"title", "Ana"}, {"body", "oi"}, {"phoneId", "d/1"}};
    box.add(old);
    box.supersede(old);   // a mesma, repostada: continua adiada
    box.add(note("pc"));
    box.supersede(note("outro do pc"));
    box.supersede({{"title", "Ana"}, {"body", "cheguei"}, {"phoneId", "d/1"}});
    m_now += SnoozeBox::kDelayMs;
    box.onTick();
    QCOMPARE(due.count(), 1);
    QCOMPARE(due.first().first().toMap().value("title").toString(), "pc");
}

QTEST_GUILESS_MAIN(TestSnoozeBox)
#include "tst_snoozebox.moc"

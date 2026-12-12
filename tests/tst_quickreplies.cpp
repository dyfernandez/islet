// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a limpeza das respostas prontas.
#include <QtTest>

#include "core/quickreplies.h"

class TestQuickReplies : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAreValid();
    void trimsAndDropsEmpty();
    void dropsRepeatsIgnoringCase();
    void keepsOrderAndLimitsCount();
    void cutsLongText();
};

void TestQuickReplies::defaultsAreValid()
{
    // O que vem de fábrica já passa pela própria limpeza sem mudar.
    QCOMPARE(QuickReplies::normalize(QuickReplies::defaults()), QuickReplies::defaults());
    QVERIFY(!QuickReplies::defaults().isEmpty());
}

void TestQuickReplies::trimsAndDropsEmpty()
{
    QCOMPARE(QuickReplies::normalize({"  ok  ", "", "   ", "👍"}), QStringList({"ok", "👍"}));
    QCOMPARE(QuickReplies::normalize({}), QStringList());
}

void TestQuickReplies::dropsRepeatsIgnoringCase()
{
    QCOMPARE(QuickReplies::normalize({"Já te respondo", "já te respondo", "JÁ TE RESPONDO", "ok"}),
             QStringList({"Já te respondo", "ok"}));
}

void TestQuickReplies::keepsOrderAndLimitsCount()
{
    QCOMPARE(QuickReplies::normalize({"a", "b", "c", "d", "e", "f"}), QStringList({"a", "b", "c", "d"}));
}

void TestQuickReplies::cutsLongText()
{
    const QString longText(100, QLatin1Char('x'));
    const QStringList result = QuickReplies::normalize({longText});
    QCOMPARE(result.size(), 1);
    QCOMPARE(result.first().size(), int(QuickReplies::kMaxLength));
}

QTEST_MAIN(TestQuickReplies)
#include "tst_quickreplies.moc"

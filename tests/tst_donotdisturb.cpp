// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o liga e desliga do Não Perturbe, com um serviço de mentira no lugar do D-Bus.
#include <QtTest>

#include "ui/donotdisturb.h"

#include <memory>

namespace {
struct Fake {
    int inhibits = 0;
    QList<uint> released;
    std::function<void(uint)> reply;   // a resposta do Plasma, entregue quando o teste quiser
    std::unique_ptr<DoNotDisturb> make()
    {
        return std::make_unique<DoNotDisturb>(
            [this](std::function<void(uint)> done) { ++inhibits; reply = std::move(done); },
            [this](uint cookie) { released << cookie; });
    }
};
}

class TestDoNotDisturb : public QObject
{
    Q_OBJECT

private slots:
    void inhibitsOnce();
    void releasesItsOwnCookie();
    void releasesLateReply();
    void offWithoutOnDoesNothing();
    void onAgainBeforeReply();
};

void TestDoNotDisturb::inhibitsOnce()
{
    Fake f; auto dnd = f.make();
    dnd->setActive(true);
    f.reply(7);
    dnd->setActive(true);
    QCOMPARE(f.inhibits, 1);
}

void TestDoNotDisturb::releasesItsOwnCookie()
{
    Fake f; auto dnd = f.make();
    dnd->setActive(true);
    f.reply(7);
    dnd->setActive(false);
    dnd->setActive(false);
    QCOMPARE(f.released, QList<uint>{7});
}

void TestDoNotDisturb::releasesLateReply()
{
    Fake f; auto dnd = f.make();
    dnd->setActive(true);
    dnd->setActive(false);   // desistiu antes de o Plasma responder
    QVERIFY(f.released.isEmpty());
    f.reply(9);
    QCOMPARE(f.released, QList<uint>{9});
}

void TestDoNotDisturb::offWithoutOnDoesNothing()
{
    Fake f; auto dnd = f.make();
    dnd->setActive(false);
    QCOMPARE(f.inhibits, 0);
    QVERIFY(f.released.isEmpty());
}

void TestDoNotDisturb::onAgainBeforeReply()
{
    Fake f; auto dnd = f.make();
    dnd->setActive(true);
    dnd->setActive(false);
    dnd->setActive(true);    // voltou antes da resposta: não pede outra
    f.reply(3);
    QCOMPARE(f.inhibits, 1);
    QVERIFY(f.released.isEmpty());
}

QTEST_GUILESS_MAIN(TestDoNotDisturb)
#include "tst_donotdisturb.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a leitura da cor de destaque do Plasma e o ajuste para o texto continuar legível.
#include <QtTest>

#include "settings/accentcolor.h"

#include <cmath>

namespace {
double contrast(const QColor &a, const QColor &b)
{
    auto lum = [](const QColor &c) {
        auto lin = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
        return 0.2126 * lin(c.redF()) + 0.7152 * lin(c.greenF()) + 0.0722 * lin(c.blueF());
    };
    const double x = lum(a) + 0.05, y = lum(b) + 0.05;
    return x > y ? x / y : y / x;
}
}

class TestAccentColor : public QObject
{
    Q_OBJECT

private slots:
    void parses();
    void readsKdeglobals();
    void keepsReadable();
    void defaultsWithoutAccent();
};

void TestAccentColor::parses()
{
    QCOMPARE(AccentColor::parse("255,0,0"), QColor(255, 0, 0));
    for (const char *bad : {"", "a,b,c", "1,2", "300,0,0"})
        QVERIFY2(!AccentColor::parse(bad).isValid(), bad);
}

void TestAccentColor::keepsReadable()
{
    QVERIFY(contrast(AccentColor::forFill(QColor("yellow")), Qt::white) >= 4.5);
    QVERIFY(contrast(AccentColor::onBlack(QColor("#000030")), Qt::black) >= 3.0);
    QCOMPARE(AccentColor::forFill(QColor("#800080")), QColor("#800080"));   // já atende: não muda
    QCOMPARE(AccentColor::onBlack(QColor("#ff8800")), QColor("#ff8800"));
}

void TestAccentColor::defaultsWithoutAccent()
{
    const AccentColor::Pair off = AccentColor::pick(QColor());
    QCOMPARE(off.line, QColor("#0A84FF"));
    QCOMPARE(off.fill, QColor("#0071E3"));
}

void TestAccentColor::readsKdeglobals()
{
    QTemporaryDir dir;
    const QString path = dir.filePath("kdeglobals");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("[General]\nAccentColor=146,61,184\n");
    file.close();
    QCOMPARE(AccentColor::fromKdeglobals(path), QColor(146, 61, 184));
    QVERIFY(!AccentColor::fromKdeglobals(dir.filePath("nao-existe")).isValid());
}

QTEST_GUILESS_MAIN(TestAccentColor)
#include "tst_accentcolor.moc"

// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa o provider dos ícones: acha o contorno e o cheio, pinta na cor pedida, cai para o
// contorno quando não há versão cheia e recusa caminhos.
#include <QtTest>

#include "ui/glyphs.h"

namespace {
// Cor do pixel mais opaco do ícone (a cor com que ele foi pintado).
QColor mainColor(const QImage &image)
{
    QColor best;
    int bestAlpha = 0;
    for (int y = 0; y < image.height(); ++y)
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() > bestAlpha) {
                bestAlpha = c.alpha();
                best = c;
            }
        }
    return best;
}
}

class TestGlyphs : public QObject
{
    Q_OBJECT

private slots:
    void outlineAndFillExist();
    void paintsInRequestedColor();
    void fillFallsBackToOutline();
    void rejectsPathsAndUnknownNames();
    void everyIconRenders();
};

void TestGlyphs::outlineAndFillExist()
{
    GlyphProvider provider;
    QSize size;
    QVERIFY(!provider.requestImage("outline/bell?color=ffffff", &size, QSize(48, 48)).isNull());
    QVERIFY(!provider.requestImage("fill/bell?color=ffffff", &size, QSize(48, 48)).isNull());
    QCOMPARE(size, QSize(48, 48));
}

void TestGlyphs::paintsInRequestedColor()
{
    GlyphProvider provider;
    QSize size;
    const QImage image = provider.requestImage("fill/bell?color=ff453a", &size, QSize(48, 48));
    const QColor c = mainColor(image);
    QCOMPARE(c.red(), 0xff);
    QCOMPARE(c.green(), 0x45);
    QCOMPARE(c.blue(), 0x3a);
}

void TestGlyphs::fillFallsBackToOutline()
{
    GlyphProvider provider;
    QSize size;
    // "timer" só existe em contorno: pedir o cheio devolve o contorno, não uma imagem vazia.
    QVERIFY(!provider.requestImage("fill/timer?color=ffffff", &size, QSize(48, 48)).isNull());
}

void TestGlyphs::rejectsPathsAndUnknownNames()
{
    GlyphProvider provider;
    QSize size;
    QVERIFY(provider.requestImage("../secret?color=ffffff", &size, QSize(48, 48)).isNull());
    QVERIFY(provider.requestImage("outline/../fill/bell?color=ffffff", &size, QSize(48, 48)).isNull());
    QVERIFY(provider.requestImage("bell?color=ffffff", &size, QSize(48, 48)).isNull());   // sem a pasta
    QVERIFY(provider.requestImage("outline/nao-existe?color=ffffff", &size, QSize(48, 48)).isNull());
}

void TestGlyphs::everyIconRenders()
{
    // Um SVG quebrado no conjunto apareceria em branco na ilha: aqui ele reprova o teste.
    GlyphProvider provider;
    QSize size;
    for (const QString &folder : {QStringLiteral("outline"), QStringLiteral("fill")}) {
        const QStringList names = QDir(QStringLiteral(":/icons/%1").arg(folder)).entryList({"*.svg"});
        QVERIFY2(names.size() > 20, qPrintable(folder));
        for (const QString &file : names) {
            const QString id = folder + "/" + file.chopped(4) + "?color=ffffff";
            QVERIFY2(!provider.requestImage(id, &size, QSize(48, 48)).isNull(), qPrintable(id));
        }
    }
}

QTEST_MAIN(TestGlyphs)
#include "tst_glyphs.moc"

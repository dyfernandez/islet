// SPDX-License-Identifier: GPL-3.0-or-later
//
// Testa a cor dominante da capa.
#include <QtTest>

#include "ui/coversampler.h"

#include <QImage>
#include <QPainter>

namespace {
QImage filled(const QColor &color)
{
    QImage image(100, 100, QImage::Format_ARGB32);
    image.fill(color);
    return image;
}
}

class TestCoverSampler : public QObject
{
    Q_OBJECT

private slots:
    void dominant();
    void grayOrDarkHasNoColor();
    void sampleSetsProperty();
};

void TestCoverSampler::dominant()
{
    QCOMPARE(CoverSampler::dominant(filled(Qt::red)).hsvHue(), 0);
    QImage image = filled(Qt::blue);
    QPainter painter(&image);
    painter.fillRect(0, 0, 100, 30, Qt::red);
    painter.end();
    QCOMPARE(CoverSampler::dominant(image).hsvHue(), 240);
}

void TestCoverSampler::grayOrDarkHasNoColor()
{
    for (const QColor &c : {QColor(Qt::black), QColor(128, 128, 128), QColor(Qt::white), QColor(30, 0, 0)})
        QVERIFY2(!CoverSampler::dominant(filled(c)).isValid(), qPrintable(c.name()));
    QVERIFY(!CoverSampler::dominant(QImage()).isValid());
}

void TestCoverSampler::sampleSetsProperty()
{
    CoverSampler sampler;
    QVERIFY(!sampler.hasColor());
    sampler.sample(filled(Qt::green));
    QVERIFY(sampler.hasColor());
    sampler.sample(QImage());
    QVERIFY(!sampler.hasColor());
    sampler.sample(filled(Qt::green));
    sampler.clear();   // a faixa nova não tem capa
    QVERIFY(!sampler.hasColor());
}

QTEST_MAIN(TestCoverSampler)
#include "tst_coversampler.moc"

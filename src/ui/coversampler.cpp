// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/coversampler.h"

QColor CoverSampler::dominant(const QImage &image)
{
    if (image.isNull())
        return {};
    // Pequena basta, e o custo não depende do tamanho da capa.
    const QImage small = image.scaled(32, 32, Qt::IgnoreAspectRatio, Qt::FastTransformation)
                             .convertToFormat(QImage::Format_ARGB32);
    struct Bucket { int count = 0; qint64 r = 0, g = 0, b = 0; } buckets[12];   // um por 30° de matiz
    int total = 0;
    for (int y = 0; y < small.height(); ++y) {
        for (int x = 0; x < small.width(); ++x) {
            const QColor c = small.pixelColor(x, y);
            if (c.alpha() < 128 || c.hsvSaturationF() < 0.25 || c.valueF() < 0.25)
                continue;
            Bucket &b = buckets[(std::max(0, c.hsvHue()) / 30) % 12];
            ++b.count; b.r += c.red(); b.g += c.green(); b.b += c.blue();
            ++total;
        }
    }
    // Uns poucos pontos coloridos numa capa cinza não fazem a cor dela.
    if (total < small.width() * small.height() / 20)
        return {};
    const Bucket *best = std::max_element(std::begin(buckets), std::end(buckets),
                                          [](const Bucket &a, const Bucket &b) { return a.count < b.count; });
    return QColor(int(best->r / best->count), int(best->g / best->count), int(best->b / best->count));
}

void CoverSampler::sample(const QImage &image)
{
    const QColor next = dominant(image);
    if (next == m_color)
        return;
    m_color = next;
    emit changed();
}

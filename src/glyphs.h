// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ícones do Islet (conjunto Phosphor, MIT; ver assets/icons/LICENSE-phosphor).
// Os SVGs vão embutidos no executável; o provider entrega cada um já na cor
// pedida, para o QML usar: image://glyph/<nome>?color=rrggbb
#pragma once

#include <QQuickImageProvider>

class GlyphProvider : public QQuickImageProvider
{
public:
    GlyphProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

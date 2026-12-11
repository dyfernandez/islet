// SPDX-License-Identifier: GPL-3.0-or-later
//
// Ícones do Islet (qml/icons/, ver qml/icons/ICONS.md). Os SVGs vão embutidos no executável;
// o provider entrega cada um já na cor pedida. Quem usa é o Icon.qml:
// image://glyph/<outline|fill>/<nome>?color=rrggbb
#pragma once

#include <QQuickImageProvider>

class GlyphProvider : public QQuickImageProvider
{
public:
    GlyphProvider();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

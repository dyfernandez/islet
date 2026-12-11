// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/glyphs.h"

#include <QBuffer>
#include <QFile>
#include <QImageReader>
#include <QRegularExpression>

GlyphProvider::GlyphProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage GlyphProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    // id = "gear?color=ffffff"
    const QString name = id.section(QLatin1Char('?'), 0, 0);
    QString color = QStringLiteral("ffffff");
    const QString query = id.section(QLatin1Char('?'), 1);
    static const QRegularExpression colorPattern(QStringLiteral("^color=([0-9a-fA-F]{6})$"));
    if (const auto match = colorPattern.match(query); match.hasMatch())
        color = match.captured(1);

    // Só nomes simples: nada de caminhos.
    static const QRegularExpression namePattern(QStringLiteral("^[a-z0-9-]+$"));
    if (!namePattern.match(name).hasMatch())
        return {};

    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("islet: ícone '%s' não existe", qPrintable(name));
        return {};
    }
    QByteArray svg = file.readAll();
    svg.replace("currentColor", ("#" + color).toLatin1());

    QBuffer buffer(&svg);
    buffer.open(QIODevice::ReadOnly);
    QImageReader reader(&buffer, "svg");
    const int edge = requestedSize.isValid() && requestedSize.width() > 0 ? requestedSize.width() : 64;
    reader.setScaledSize(QSize(edge, edge));
    const QImage image = reader.read();
    if (image.isNull()) {
        qWarning("islet: não consegui ler o ícone '%s': %s", qPrintable(name), qPrintable(reader.errorString()));
        return {};
    }
    if (size)
        *size = image.size();
    return image;
}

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
    // id = "outline/bell?color=ffffff" (ou "fill/bell?...")
    const QString name = id.section(QLatin1Char('?'), 0, 0);
    QString color = QStringLiteral("ffffff");
    const QString query = id.section(QLatin1Char('?'), 1);
    static const QRegularExpression colorPattern(QStringLiteral("^color=([0-9a-fA-F]{6})$"));
    if (const auto match = colorPattern.match(query); match.hasMatch())
        color = match.captured(1);

    // Só nomes simples: nada de caminhos.
    static const QRegularExpression namePattern(QStringLiteral("^(outline|fill)/[a-z0-9-]+$"));
    if (!namePattern.match(name).hasMatch())
        return {};

    QFile file(QStringLiteral(":/icons/%1.svg").arg(name));
    // Nem todo ícone tem versão cheia: sem ela, usa o contorno.
    if (!file.exists() && name.startsWith(QLatin1String("fill/")))
        file.setFileName(QStringLiteral(":/icons/outline/%1.svg").arg(name.mid(5)));
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning("islet: ícone '%s' não existe", qPrintable(name));
        return {};
    }
    QByteArray svg = file.readAll();
    // Os SVGs do conjunto são brancos; a cor de verdade vem do QML.
    svg.replace("#FFFFFF", ("#" + color).toLatin1());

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

// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/linkopener.h"

#include <QDesktopServices>
#include <QUrl>

bool LinkOpener::open(const QString &url)
{
    // O LinkExtractor já só entrega http(s); conferir de novo aqui é a última trava antes de
    // entregar o endereço ao sistema (que abriria também file:, mailto: etc.).
    const QUrl parsed(url, QUrl::StrictMode);
    const QString scheme = parsed.scheme().toLower();
    if (!parsed.isValid() || (scheme != QLatin1String("http") && scheme != QLatin1String("https")))
        return false;
    return QDesktopServices::openUrl(parsed);
}

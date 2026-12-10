// SPDX-License-Identifier: GPL-3.0-or-later

#include "config.h"

#include <QStandardPaths>

namespace {
const QString kApps = QStringLiteral("Filter/IgnoredApps");
const QString kTitles = QStringLiteral("Filter/IgnoredTitles");
} // namespace

Config::Config(QObject *parent)
    : QObject(parent)
    // Caminho explícito: o Qt, sozinho, usaria islet.ini em vez de islet.conf.
    , m_settings(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                     + QStringLiteral("/islet/islet.conf"),
                 QSettings::IniFormat)
{
}

QString Config::filePath() const
{
    return m_settings.fileName();
}

QStringList Config::readList(const QString &key)
{
    // Em INI, "a, b" vira uma lista; um valor único vira uma lista de um item.
    QStringList items;
    for (const QString &item : m_settings.value(key).toStringList()) {
        const QString trimmed = item.trimmed();
        if (!trimmed.isEmpty())
            items << trimmed;
    }
    return items;
}

void Config::writeList(const QString &key, const QStringList &items)
{
    if (items.isEmpty())
        m_settings.remove(key);
    else
        m_settings.setValue(key, items);
    m_settings.sync();
    emit changed();
}

QStringList Config::ignoredApps() { return readList(kApps); }
void Config::setIgnoredApps(const QStringList &apps) { writeList(kApps, apps); }
QStringList Config::ignoredTitles() { return readList(kTitles); }
void Config::setIgnoredTitles(const QStringList &titles) { writeList(kTitles, titles); }

void Config::reload()
{
    m_settings.sync();
    emit changed();
}

bool Config::isIgnored(const QString &app, const QString &title)
{
    m_settings.sync();   // pega mudanças feitas no arquivo com a ilha rodando

    for (const QString &ignored : readList(kApps)) {
        if (app.compare(ignored, Qt::CaseInsensitive) == 0)
            return true;
    }
    for (const QString &fragment : readList(kTitles)) {
        if (title.contains(fragment, Qt::CaseInsensitive))
            return true;
    }
    return false;
}

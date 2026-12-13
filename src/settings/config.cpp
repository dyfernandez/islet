// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings/config.h"

#include "core/quickreplies.h"
#include "core/viplist.h"

#include <QGuiApplication>
#include <QScreen>
#include <QStandardPaths>

namespace {
const QString kApps = QStringLiteral("Filter/IgnoredApps");
const QString kTitles = QStringLiteral("Filter/IgnoredTitles");
const QString kVip = QStringLiteral("VIP/Names");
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

int Config::longBreakMinutes()
{
    const int v = m_settings.value(QStringLiteral("Focus/LongBreak"), 15).toInt();
    return v == 10 || v == 30 ? v : 15;
}

void Config::setLongBreakMinutes(int minutes)
{
    if (minutes != 10 && minutes != 15 && minutes != 30)
        return;
    m_settings.setValue(QStringLiteral("Focus/LongBreak"), minutes);
    m_settings.sync();
    emit changed();
}

QString Config::lastFocusPreset()
{
    return m_settings.value(QStringLiteral("Focus/Last"), QStringLiteral("25+5")).toString();
}

void Config::setLastFocusPreset(const QString &preset)
{
    m_settings.setValue(QStringLiteral("Focus/Last"), preset);
    m_settings.sync();
    emit changed();
}

int Config::lastTimerSeconds()
{
    return m_settings.value(QStringLiteral("Timer/LastSeconds"), 1500).toInt();
}

void Config::setLastTimerSeconds(int seconds)
{
    m_settings.setValue(QStringLiteral("Timer/LastSeconds"), seconds);
    m_settings.sync();
    emit changed();
}

QStringList Config::vipNames() { return readList(kVip); }
void Config::setVipNames(const QStringList &names) { writeList(kVip, names); }

QStringList Config::quickReplies()
{
    // "Custom" marca que o usuário já mexeu: aí uma lista vazia quer dizer "sem botões".
    if (!readBool(QStringLiteral("Replies/Custom"), false))
        return QuickReplies::defaults();
    return QuickReplies::normalize(readList(QStringLiteral("Replies/Quick")));
}

void Config::setQuickReplies(const QStringList &replies)
{
    const QStringList clean = QuickReplies::normalize(replies);
    if (clean.isEmpty())
        m_settings.remove(QStringLiteral("Replies/Quick"));
    else
        m_settings.setValue(QStringLiteral("Replies/Quick"), clean);
    m_settings.setValue(QStringLiteral("Replies/Custom"), true);
    m_settings.sync();
    emit changed();
}

void Config::resetQuickReplies()
{
    m_settings.remove(QStringLiteral("Replies"));
    m_settings.sync();
    emit changed();
}

QString Config::homeTrigger()
{
    const QString value = m_settings.value(QStringLiteral("Home/Trigger"), QStringLiteral("edge")).toString();
    return value == QLatin1String("rest") || value == QLatin1String("command") ? value : QStringLiteral("edge");
}

void Config::setHomeTrigger(const QString &trigger)
{
    if (trigger != QLatin1String("edge") && trigger != QLatin1String("rest") && trigger != QLatin1String("command"))
        return;
    m_settings.setValue(QStringLiteral("Home/Trigger"), trigger);
    m_settings.sync();
    emit changed();
}

bool Config::takeWelcome()
{
    if (readBool(QStringLiteral("Welcome/Shown"), false))
        return false;
    writeBool(QStringLiteral("Welcome/Shown"), true);
    return true;
}

bool Config::readBool(const QString &key, bool fallback)
{
    return m_settings.value(key, fallback).toBool();
}

void Config::writeBool(const QString &key, bool value)
{
    m_settings.setValue(key, value);
    m_settings.sync();
    emit changed();
}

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

bool Config::isVip(const QString &title, const QString &body)
{
    m_settings.sync();   // como nos filtros: vale a edição feita no arquivo com a ilha rodando
    return VipList::matches(readList(kVip), title, body);
}

void Config::setScreenChoice(const QString &name)
{
    if (name == screenChoice())
        return;
    m_settings.setValue(QStringLiteral("Display/Screen"), name);
    m_settings.sync();
    emit changed();
    emit screenChoiceChanged();
}

QStringList Config::screenNames() const
{
    QStringList names;
    for (QScreen *screen : QGuiApplication::screens()) {
        if (!screen->name().isEmpty())
            names << screen->name();
    }
    return names;
}

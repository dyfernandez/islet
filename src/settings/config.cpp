// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings/config.h"

#include <QGuiApplication>
#include <QProcess>
#include <QScreen>
#include <QStandardPaths>
#include <algorithm>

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
    // Iniciar com a sessão: só existe se o serviço foi instalado (cmake --install).
    // is-enabled devolve 0 quando ligado e 1 quando desligado; "not-found" é outro caso.
    QProcess probe;
    probe.start(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("is-enabled"), QStringLiteral("islet.service")});
    if (probe.waitForFinished(3000)) {
        const QString out = QString::fromUtf8(probe.readAllStandardOutput()).trimmed();
        m_autostartAvailable = !out.isEmpty() && out != QLatin1String("not-found");
        m_autostart = out == QLatin1String("enabled");
    }

    // O Plasma guarda a velocidade das animações em kdeglobals ([KDE] AnimationDurationFactor).
    QSettings kde(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                      + QStringLiteral("/kdeglobals"),
                  QSettings::IniFormat);
    bool ok = false;
    const qreal factor = kde.value(QStringLiteral("KDE/AnimationDurationFactor"), 1.0).toReal(&ok);
    m_motionScale = ok ? std::clamp(factor, 0.0, 10.0) : 1.0;
    // Só para desenvolver: ISLET_MOTION_SCALE=8 roda as animações 8 vezes mais lentas.
    if (qEnvironmentVariableIsSet("ISLET_MOTION_SCALE")) {
        bool envOk = false;
        const qreal env = qEnvironmentVariable("ISLET_MOTION_SCALE").toDouble(&envOk);
        if (envOk)
            m_motionScale = std::clamp(env, 0.0, 20.0);
    }
    m_reduceMotion = m_motionScale <= 0.0 || m_settings.value(QStringLiteral("Motion/Reduce"), false).toBool();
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

void Config::setAutostart(bool on)
{
    if (!m_autostartAvailable || on == m_autostart)
        return;
    // Sem --now: o que muda é o próximo login. A ilha que está rodando não é tocada.
    QProcess run;
    run.start(QStringLiteral("systemctl"), {QStringLiteral("--user"), on ? QStringLiteral("enable") : QStringLiteral("disable"),
                                            QStringLiteral("islet.service")});
    if (run.waitForFinished(5000) && run.exitCode() == 0)
        m_autostart = on;
    emit autostartChanged();   // também quando falhou: o interruptor volta ao valor real
}

void Config::setReduceMotionSetting(bool on)
{
    m_settings.setValue(QStringLiteral("Motion/Reduce"), on);
    m_settings.sync();
    m_reduceMotion = m_motionScale <= 0.0 || on;
    emit changed();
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

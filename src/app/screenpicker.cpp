// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/screenpicker.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>

#include <climits>

ScreenPicker::ScreenPicker(std::optional<QString> forcedName)
    : m_forced(std::move(forcedName))
{
}

QScreen *ScreenPicker::findByName(const QString &name)
{
    for (QScreen *screen : QGuiApplication::screens()) {
        if (!screen->name().isEmpty() && screen->name() == name)
            return screen;
    }
    return nullptr;
}

QStringList ScreenPicker::availableNames()
{
    QStringList names;
    for (QScreen *screen : QGuiApplication::screens())
        names << screen->name();
    return names;
}

QScreen *ScreenPicker::pick() const
{
    if (m_forced)
        return findByName(*m_forced);
    QSettings saved(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                        + QStringLiteral("/islet/islet.conf"),
                    QSettings::IniFormat);
    if (QScreen *chosen = findByName(saved.value(QStringLiteral("Display/Screen")).toString()))
        return chosen;
    return findByName(kdePrimaryOutputName());   // sem escolha: o Qt usa o monitor dele
}

QString ScreenPicker::primaryFromKscreenJson(const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    QString best;
    int bestPriority = INT_MAX;
    for (const QJsonValue &value : doc.object().value(QLatin1String("outputs")).toArray()) {
        const QJsonObject output = value.toObject();
        if (!output.value(QLatin1String("enabled")).toBool())
            continue;
        const int priority = output.value(QLatin1String("priority")).toInt(INT_MAX);
        if (priority < bestPriority) {
            bestPriority = priority;
            best = output.value(QLatin1String("name")).toString();
        }
    }
    return best;
}

QString ScreenPicker::kdePrimaryOutputName()
{
    QProcess process;
    process.start(QStringLiteral("kscreen-doctor"), {QStringLiteral("-j")});
    if (!process.waitForFinished(2000)) {
        process.kill();
        return {};
    }
    return primaryFromKscreenJson(process.readAllStandardOutput());
}

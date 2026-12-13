// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/accentcolor.h"

#include "settings/config.h"

#include <QSettings>
#include <QStandardPaths>

#include <cmath>

namespace {
double luminance(const QColor &c)
{
    auto linear = [](double v) { return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * linear(c.redF()) + 0.7152 * linear(c.greenF()) + 0.0722 * linear(c.blueF());
}

// Anda 5% por vez na direção de `target` até o contraste com `against` bastar.
QColor until(QColor color, const QColor &against, double wanted, const QColor &target)
{
    for (int i = 0; i < 100; ++i) {
        const double a = luminance(color) + 0.05, b = luminance(against) + 0.05;
        if (std::max(a, b) / std::min(a, b) >= wanted)
            break;
        auto step = [](int from, int to) { return from + int(std::round((to - from) * 0.05)) + (to > from) - (to < from); };
        color = QColor(std::clamp(step(color.red(), target.red()), 0, 255),
                       std::clamp(step(color.green(), target.green()), 0, 255),
                       std::clamp(step(color.blue(), target.blue()), 0, 255));
    }
    return color;
}
} // namespace

AccentColor::AccentColor(Config *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
{
    // Lida uma vez, ao subir: trocar a cor no Plasma vale depois de reiniciar a ilha.
    m_accent = fromKdeglobals(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                              + QStringLiteral("/kdeglobals"));
    m_pair = pick(config->plasmaAccent() ? m_accent : QColor());
    connect(config, &Config::changed, this, &AccentColor::refresh);
}

QColor AccentColor::parse(const QString &kdeValue)
{
    const QStringList parts = kdeValue.split(QLatin1Char(','));
    if (parts.size() < 3)
        return {};
    int rgb[3];
    for (int i = 0; i < 3; ++i) {
        bool ok = false;
        rgb[i] = parts.at(i).trimmed().toInt(&ok);
        if (!ok || rgb[i] < 0 || rgb[i] > 255)
            return {};
    }
    return QColor(rgb[0], rgb[1], rgb[2]);
}

QColor AccentColor::fromKdeglobals(const QString &path)
{
    const QSettings kde(path, QSettings::IniFormat);
    // O QSettings trata a seção [General] como a raiz: a chave é só "AccentColor".
    // E "r,g,b" chega como uma lista.
    return parse(kde.value(QStringLiteral("AccentColor")).toStringList().join(QLatin1Char(',')));
}

QColor AccentColor::forFill(const QColor &color) { return until(color, Qt::white, 4.5, Qt::black); }
QColor AccentColor::onBlack(const QColor &color) { return until(color, Qt::black, 3.0, Qt::white); }

AccentColor::Pair AccentColor::pick(const QColor &accent)
{
    if (!accent.isValid())
        return {QColor(0x00, 0x71, 0xE3), QColor(0x0A, 0x84, 0xFF)};
    return {forFill(accent), onBlack(accent)};
}

void AccentColor::refresh()
{
    const Pair next = pick(m_config->plasmaAccent() ? m_accent : QColor());
    if (next.fill == m_pair.fill && next.line == m_pair.line)
        return;
    m_pair = next;
    emit changed();
}

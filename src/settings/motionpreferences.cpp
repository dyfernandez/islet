// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/motionpreferences.h"

#include "settings/config.h"

#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

MotionPreferences::MotionPreferences(Config *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
{
    // O Plasma guarda a velocidade das animações em kdeglobals.
    QSettings kde(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                      + QStringLiteral("/kdeglobals"),
                  QSettings::IniFormat);
    std::optional<QString> devOverride;
    if (qEnvironmentVariableIsSet("ISLET_MOTION_SCALE"))
        devOverride = qEnvironmentVariable("ISLET_MOTION_SCALE");
    m_scale = scaleFrom(kde.value(QStringLiteral("KDE/AnimationDurationFactor")), devOverride);
    m_reduce = effectiveReduce(m_scale, m_config->reduceMotionSetting());
    connect(m_config, &Config::changed, this, &MotionPreferences::recompute);
}

qreal MotionPreferences::scaleFrom(const QVariant &kdeFactor, const std::optional<QString> &devOverride)
{
    bool ok = false;
    const qreal factor = kdeFactor.toReal(&ok);
    qreal scale = ok ? std::clamp(factor, 0.0, 10.0) : 1.0;
    if (devOverride) {
        bool envOk = false;
        const qreal value = devOverride->toDouble(&envOk);
        if (envOk)
            scale = std::clamp(value, 0.0, 20.0);
    }
    return scale;
}

int MotionPreferences::durationFor(int ms, qreal scale, bool reduce)
{
    if (scale <= 0)
        return 0;
    return reduce ? 120 : int(std::floor(ms * scale + 0.5));   // arredonda como o Math.round
}

bool MotionPreferences::effectiveReduce(qreal scale, bool userSetting)
{
    return scale <= 0.0 || userSetting;
}

void MotionPreferences::recompute()
{
    const bool reduce = effectiveReduce(m_scale, m_config->reduceMotionSetting());
    if (reduce == m_reduce)
        return;
    m_reduce = reduce;
    emit changed();
}

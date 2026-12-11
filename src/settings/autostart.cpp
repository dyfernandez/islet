// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/autostart.h"

#include <QProcess>

Autostart::Autostart(QObject *parent)
    : QObject(parent)
{
    // is-enabled devolve 0 quando ligado e 1 quando desligado; "not-found" é outro caso.
    QProcess probe;
    probe.start(QStringLiteral("systemctl"),
                {QStringLiteral("--user"), QStringLiteral("is-enabled"), QStringLiteral("islet.service")});
    if (probe.waitForFinished(3000)) {
        const State state = parseIsEnabled(QString::fromUtf8(probe.readAllStandardOutput()));
        m_available = state.available;
        m_enabled = state.enabled;
    }
}

Autostart::State Autostart::parseIsEnabled(const QString &output)
{
    const QString out = output.trimmed();
    return {!out.isEmpty() && out != QLatin1String("not-found"), out == QLatin1String("enabled")};
}

void Autostart::setEnabled(bool on)
{
    if (!m_available || on == m_enabled)
        return;
    // Sem --now: o que muda é o próximo login. A ilha que está rodando não é tocada.
    QProcess run;
    run.start(QStringLiteral("systemctl"),
              {QStringLiteral("--user"), on ? QStringLiteral("enable") : QStringLiteral("disable"),
               QStringLiteral("islet.service")});
    if (run.waitForFinished(5000) && run.exitCode() == 0)
        m_enabled = on;
    emit changed();   // também quando falhou: o interruptor volta ao valor real
}

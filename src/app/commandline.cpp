// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/commandline.h"

#include "features/countdown.h"

CommandLine::CommandLine()
    : m_screenOption(QStringLiteral("screen"),
                     QStringLiteral("Monitor onde a ilha aparece (ex.: HDMI-A-1). "
                                    "Sem isto, usa o monitor principal do KDE."),
                     QStringLiteral("nome"))
    , m_settingsOption(QStringLiteral("settings"),
                       QStringLiteral("Abre o painel de configurações (e inicia a ilha, se ela não estiver rodando)."))
    , m_toggleOption(QStringLiteral("toggle"),
                     QStringLiteral("Abre ou fecha o início da ilha (para ligar a um atalho do KDE)."))
    , m_timerOption(QStringLiteral("timer"),
                    QStringLiteral("Começa um timer (ex.: 10, 10m, 90s, 1h30). O nome opcional vai depois: islet --timer 10m massa."),
                    QStringLiteral("duração"))
    , m_demoOption(QStringLiteral("demo"),
                   QStringLiteral("Mostra, em sequência, avisos falsos de cada estado da ilha (precisa que a ilha de verdade esteja parada)."))
    , m_snapshotOption(QStringLiteral("snapshot"),
                       QStringLiteral("Para quem desenvolve: percorre a demo sem abrir janela de verdade e grava um PNG de cada estado na pasta indicada."),
                       QStringLiteral("pasta"))
{
    m_parser.setApplicationDescription(QStringLiteral("Dynamic island for KDE Plasma"));
    m_parser.addHelpOption();
    m_parser.addPositionalArgument(QStringLiteral("doctor"),
                                   QStringLiteral("Confere a instalação (sessão Wayland, KDE Connect, serviço...) e diz o que falta."),
                                   QStringLiteral("[doctor]"));
    m_parser.addOption(m_screenOption);
    m_parser.addOption(m_settingsOption);
    m_parser.addOption(m_toggleOption);
    m_parser.addOption(m_timerOption);
    m_parser.addOption(m_demoOption);
    m_parser.addOption(m_snapshotOption);
}

bool CommandLine::timerIsValid() const
{
    return !hasTimer() || Countdown::parseSeconds(timerSpec()) >= 0;
}

std::optional<int> CommandLine::process(const QStringList &arguments)
{
    m_parser.process(arguments);   // --help e opção desconhecida: mostra e sai
    if (!timerIsValid()) {
        qCritical("islet: duração '%s' não entendida. Exemplos: 10, 10m, 90s, 1h30, 25:00", qPrintable(timerSpec()));
        return 2;
    }
    return std::nullopt;
}

bool CommandLine::parse(const QStringList &arguments)
{
    m_error.clear();
    if (!m_parser.parse(arguments)) {
        m_error = m_parser.errorText();
        return false;
    }
    if (!timerIsValid()) {
        m_error = QStringLiteral("duração '%1' não entendida").arg(timerSpec());
        return false;
    }
    return true;
}

std::optional<QString> CommandLine::screen() const
{
    if (!m_parser.isSet(m_screenOption))
        return std::nullopt;
    return m_parser.value(m_screenOption);
}

std::optional<QString> CommandLine::snapshotDir() const
{
    if (!m_parser.isSet(m_snapshotOption))
        return std::nullopt;
    return m_parser.value(m_snapshotOption);
}

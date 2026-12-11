// SPDX-License-Identifier: GPL-3.0-or-later
//
// Lê e valida os argumentos de `islet` (--screen, --settings, --toggle, --timer, --demo, --snapshot).
#pragma once

#include <QCommandLineParser>
#include <QString>
#include <QStringList>

#include <optional>

class CommandLine
{
public:
    CommandLine();

    // Uso normal: trata --help e opção desconhecida como o Qt (mostra e sai). Devolve o
    // código de saída se o programa deve parar já (duração do --timer inválida), ou nullopt.
    std::optional<int> process(const QStringList &arguments);

    // Para testes: não sai nem imprime. false se algo está errado (texto em errorText()).
    bool parse(const QStringList &arguments);
    QString errorText() const { return m_error; }

    std::optional<QString> screen() const;      // --screen NOME
    bool settings() const { return m_parser.isSet(m_settingsOption); }
    bool toggle() const { return m_parser.isSet(m_toggleOption); }
    bool demo() const { return m_parser.isSet(m_demoOption); }
    // --snapshot PASTA (para quem desenvolve): desenha cada estado da demo sem tela e grava um PNG.
    std::optional<QString> snapshotDir() const;
    // `islet doctor`: diagnostica a instalação e sai (o "doctor" é a primeira palavra solta).
    bool doctor() const { return !hasTimer() && m_parser.positionalArguments().value(0) == QLatin1String("doctor"); }
    bool hasTimer() const { return m_parser.isSet(m_timerOption); }
    QString timerSpec() const { return m_parser.value(m_timerOption); }
    // Nome opcional do timer: tudo que vem depois das opções.
    QString timerLabel() const { return m_parser.positionalArguments().join(QLatin1Char(' ')); }

private:
    bool timerIsValid() const;

    QCommandLineParser m_parser;
    QCommandLineOption m_screenOption;
    QCommandLineOption m_settingsOption;
    QCommandLineOption m_toggleOption;
    QCommandLineOption m_timerOption;
    QCommandLineOption m_demoOption;
    QCommandLineOption m_snapshotOption;
    QString m_error;
};

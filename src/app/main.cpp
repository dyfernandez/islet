// SPDX-License-Identifier: GPL-3.0-or-later

#include <QGuiApplication>
#include <QScreen>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>

#include "app/commandline.h"
#include "app/ipcservice.h"
#include "app/layerwindow.h"
#include "app/screenpicker.h"
#include "settings/config.h"
#include "settings/settingspanel.h"
#include "features/countdown.h"
#include "ui/glyphs.h"
#include "sources/notifications.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("islet"));
    // Liga as janelas do Islet à entrada do menu (org.islet.Islet.desktop).
    app.setDesktopFileName(QStringLiteral("org.islet.Islet"));
    // Sem isto, fechar a janela (ou escondê-la) encerraria o programa.
    app.setQuitOnLastWindowClosed(false);

    if (app.platformName() != QLatin1String("wayland")) {
        qCritical("islet: só funciona em sessão Wayland (plataforma atual: %s)",
                  qPrintable(app.platformName()));
        return 1;
    }

    CommandLine cli;
    if (const auto exitCode = cli.process(app.arguments()))
        return *exitCode;
    const ScreenPicker screenPicker(cli.screen());

    // `islet --settings` / `--toggle` / `--timer` com a ilha já rodando: só pedem a ela.
    if (cli.settings() || cli.toggle() || cli.hasTimer()) {
        const bool asked = cli.hasTimer()
            ? IpcService::askRunning(QStringLiteral("startTimer"), {cli.timerSpec(), cli.timerLabel()})
            : IpcService::askRunning(cli.settings() ? QStringLiteral("open") : QStringLiteral("toggleHome"));
        if (asked)
            return 0;
    }

    QScreen *targetScreen = screenPicker.pick();
    if (screenPicker.isForced() && !targetScreen) {
        qCritical("islet: monitor '%s' não encontrado. Disponíveis: %s", qPrintable(screenPicker.forcedName()),
                  qPrintable(ScreenPicker::availableNames().join(QStringLiteral(", "))));
        return 1;
    }

    // Só uma ilha por sessão: uma segunda cópia (por exemplo, rodada à mão com o
    // serviço ligado) sai em silêncio em vez de mostrar duas pílulas.
    if (!IpcService::claimName()) {
        if (cli.demo())
            qWarning("islet: o --demo precisa da ilha parada. Rode: systemctl --user stop islet");
        else
            qWarning("islet: já existe outra instância rodando; saindo.");
        return cli.demo() ? 1 : 0;
    }

    QQmlApplicationEngine engine;
    Config config;
    LayerWindow layerWindow(&config, &screenPicker);
    Countdown countdown;
    engine.rootContext()->setContextProperty(QStringLiteral("countdown"), &countdown);
    engine.rootContext()->setContextProperty(QStringLiteral("config"), &config);
    engine.rootContext()->setContextProperty(QStringLiteral("demoMode"), cli.demo());
    // O QML chama os comandos pelo nome "settings" (abrir o painel, atalhos do timer...).
    IpcService ipc(&countdown);
    SettingsPanel settingsPanel(&engine, &config);
    QObject::connect(&ipc, &IpcService::settingsRequested, &settingsPanel, &SettingsPanel::show);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &ipc);
    ipc.publish();
    engine.rootContext()->setContextProperty(QStringLiteral("layerControl"), &layerWindow);
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider);   // o engine passa a ser o dono
    engine.addImageProvider(QStringLiteral("glyph"), new GlyphProvider);
    engine.loadFromModule("Islet", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
    if (!window) {
        qCritical("islet: o item raiz do QML não é uma janela");
        return 1;
    }

    layerWindow.attach(window, targetScreen);
    layerWindow.show();
    if (cli.settings())
        settingsPanel.show();
    if (cli.hasTimer())
        countdown.start(cli.timerSpec(), cli.timerLabel());

    return app.exec();
}


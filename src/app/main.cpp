// SPDX-License-Identifier: GPL-3.0-or-later

#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>

#include <LayerShellQt/Window>

#include "app/commandline.h"
#include "app/ipcservice.h"
#include "app/screenpicker.h"
#include "settings/config.h"
#include "settings/settingspanel.h"
#include "features/countdown.h"
#include "ui/glyphs.h"
#include "sources/notifications.h"

namespace {

// Deixa o QML pedir o teclado só quando precisa (campo de resposta). No resto do
// tempo a ilha nunca recebe teclado, para não roubar o foco de quem você está usando.
class LayerControl : public QObject
{
    Q_OBJECT
public:
    void setWindow(LayerShellQt::Window *layer) { m_layer = layer; }
    Q_INVOKABLE void setKeyboardFocus(bool wanted)
    {
        if (!m_layer)
            return;
        m_layer->setKeyboardInteractivity(wanted ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                                                 : LayerShellQt::Window::KeyboardInteractivityNone);
    }

private:
    LayerShellQt::Window *m_layer = nullptr;
};

} // namespace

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
    LayerControl layerControl;
    Config config;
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
    engine.rootContext()->setContextProperty(QStringLiteral("layerControl"), &layerControl);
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

    // Transforma a janela em uma camada flutuante colada no topo, no centro.
    // "Layer-shell" é o protocolo do Wayland que deixa uma janela flutuar sobre
    // tudo, sem borda e sem roubar o foco (como barras e painéis). Precisa ser
    // configurado antes de mostrar a janela.
    auto *layer = LayerShellQt::Window::get(window);
    layer->setScope(QStringLiteral("islet"));
    layerControl.setWindow(layer);
    if (targetScreen) {
        // O layer-shell tem a própria noção de monitor; a do QWindow não basta.
        window->setScreen(targetScreen);
        layer->setScreen(targetScreen);
    }
    // Top fica acima das janelas, mas abaixo de tela cheia; Overlay fica acima de tudo.
    // Vale também em tempo de execução: o painel de configurações pode trocar.
    auto applyLayer = [layer, &config] {
        layer->setLayer(config.overFullscreen() ? LayerShellQt::Window::LayerOverlay
                                                : LayerShellQt::Window::LayerTop);
    };
    applyLayer();
    QObject::connect(&config, &Config::changed, &app, applyLayer);
    layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop));
    layer->setMargins(QMargins(0, 0, 0, 0));                         // colada no topo: a pílula tem 6 px de folga por dentro, e a borda ativa precisa do pixel 0
    layer->setExclusiveZone(-1);                                     // não empurra outras janelas
    layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);

    window->show();
    if (cli.settings())
        settingsPanel.show();
    if (cli.hasTimer())
        countdown.start(cli.timerSpec(), cli.timerLabel());

    // Ao bloquear a tela (ou o monitor apagar/reconectar) o Plasma pode ficar sem
    // nenhuma saída por um instante; o Qt cria uma tela fantasma e a janela da ilha
    // fica presa nela, invisível. Quando as telas mudam, espera assentar (vários
    // sinais seguidos) e recria a janela no monitor certo. O layer-shell só aceita
    // trocar de monitor antes de a janela ser mostrada, por isso o hide/show.
    auto *rescreen = new QTimer(&app);
    rescreen->setSingleShot(true);
    rescreen->setInterval(700);
    QObject::connect(rescreen, &QTimer::timeout, &app, [&]() {
        QScreen *screen = screenPicker.pick();
        if (!screen)
            return;
        qInfo("islet: telas mudaram; movendo a ilha para %s", qPrintable(screen->name()));
        window->hide();
        window->setScreen(screen);
        layer->setScreen(screen);
        window->show();
    });
    QObject::connect(&config, &Config::screenChoiceChanged, rescreen, qOverload<>(&QTimer::start));
    QObject::connect(&app, &QGuiApplication::screenAdded, rescreen, qOverload<>(&QTimer::start));
    QObject::connect(&app, &QGuiApplication::screenRemoved, rescreen, qOverload<>(&QTimer::start));

    return app.exec();
}

#include "main.moc"

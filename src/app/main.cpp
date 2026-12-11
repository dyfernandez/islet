// SPDX-License-Identifier: GPL-3.0-or-later

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDBusMessage>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QScreen>
#include <QTimer>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickWindow>

#include <LayerShellQt/Window>

#include "settings/config.h"
#include "features/countdown.h"
#include "ui/glyphs.h"
#include "sources/notifications.h"

namespace {

// Pergunta ao KDE qual é o monitor principal (o de menor número de prioridade
// entre os ligados). No Wayland o Qt não sabe isso sozinho. Devolve "" se o
// kscreen-doctor não existir ou falhar; aí a ilha usa o monitor padrão do Qt.
QString kdePrimaryOutputName()
{
    QProcess process;
    process.start(QStringLiteral("kscreen-doctor"), {QStringLiteral("-j")});
    if (!process.waitForFinished(2000)) {
        process.kill();
        return {};
    }

    const QJsonDocument doc = QJsonDocument::fromJson(process.readAllStandardOutput());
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

// Abre o painel de configurações (uma janela normal, criada na primeira vez que
// alguém clica na engrenagem).
class SettingsLauncher : public QObject
{
    Q_OBJECT
    // Exposto no D-Bus para o `islet --settings` pedir à ilha que já roda para abrir o painel.
    Q_CLASSINFO("D-Bus Interface", "org.islet.Islet")
public:
    SettingsLauncher(QQmlEngine *engine, Config *config, Countdown *countdown)
        : m_engine(engine), m_config(config), m_countdown(countdown) {}
    ~SettingsLauncher() override { delete m_window; }

    // `islet --timer 10m "massa"`: começa um timer. Devolve false se a duração não for entendida.
    Q_INVOKABLE bool startTimer(const QString &spec, const QString &label) { return m_countdown->start(spec, label); }

    // Botões da seção "Testar" do painel.
    Q_INVOKABLE void testNotification()
    {
        QDBusMessage call = QDBusMessage::createMethodCall(
            QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
            QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
        call << QStringLiteral("Islet teste") << uint(0) << QString() << QStringLiteral("Notificação de teste")
             << QStringLiteral("A ilha está funcionando.") << QStringList() << QVariantMap() << 5000;
        QDBusConnection::sessionBus().asyncCall(call);
    }

    // `islet --toggle`: abre ou fecha o início.
    Q_INVOKABLE void toggleHome() { emit homeToggleRequested(); }

    Q_INVOKABLE void open()
    {
        if (!m_window) {
            QQmlComponent component(m_engine, QStringLiteral("Islet"), QStringLiteral("SettingsWindow"));
            m_window = qobject_cast<QQuickWindow *>(component.create());
            if (!m_window) {
                qWarning("islet: não consegui criar o painel de configurações: %s",
                         qPrintable(component.errorString()));
                return;
            }
        }
        m_config->reload();   // pode ter sido editado à mão
        m_window->show();
        m_window->raise();
        m_window->requestActivate();
    }

signals:
    void homeToggleRequested();

private:
    QQmlEngine *m_engine;
    Config *m_config;
    Countdown *m_countdown;
    QQuickWindow *m_window = nullptr;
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

    // --screen NOME força o monitor (nomes: kscreen-doctor -o). Sem a opção, a ilha
    // usa o monitor principal do KDE.
    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Dynamic island for KDE Plasma"));
    parser.addHelpOption();
    QCommandLineOption screenOption(QStringLiteral("screen"),
                                    QStringLiteral("Monitor onde a ilha aparece (ex.: HDMI-A-1). "
                                                   "Sem isto, usa o monitor principal do KDE."),
                                    QStringLiteral("nome"));
    parser.addOption(screenOption);
    QCommandLineOption settingsOption(QStringLiteral("settings"),
                                      QStringLiteral("Abre o painel de configurações (e inicia a ilha, se ela não estiver rodando)."));
    parser.addOption(settingsOption);
    QCommandLineOption toggleOption(QStringLiteral("toggle"),
                                    QStringLiteral("Abre ou fecha o início da ilha (para ligar a um atalho do KDE)."));
    parser.addOption(toggleOption);
    QCommandLineOption timerOption(QStringLiteral("timer"),
                                   QStringLiteral("Começa um timer (ex.: 10, 10m, 90s, 1h30). O nome opcional vai depois: islet --timer 10m massa."),
                                   QStringLiteral("duração"));
    parser.addOption(timerOption);
    QCommandLineOption demoOption(QStringLiteral("demo"),
                                  QStringLiteral("Mostra, em sequência, avisos falsos de cada estado da ilha (precisa que a ilha de verdade esteja parada)."));
    parser.addOption(demoOption);
    parser.process(app);

    // Escolhe o monitor: o forçado por --screen ou o principal do KDE. Roda no
    // começo e de novo sempre que as telas mudam (ver mais abaixo).
    const bool forced = parser.isSet(screenOption);
    const QString forcedName = parser.value(screenOption);
    // Ordem: --screen, o monitor escolhido no painel, o principal do KDE.
    auto findScreen = [&](const QString &name) -> QScreen * {
        for (QScreen *screen : app.screens()) {
            if (!screen->name().isEmpty() && screen->name() == name)
                return screen;
        }
        return nullptr;
    };
    auto pickScreen = [&]() -> QScreen * {
        if (forced)
            return findScreen(forcedName);
        QSettings saved(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                            + QStringLiteral("/islet/islet.conf"),
                        QSettings::IniFormat);
        if (QScreen *chosen = findScreen(saved.value(QStringLiteral("Display/Screen")).toString()))
            return chosen;
        return findScreen(kdePrimaryOutputName());   // sem escolha: o Qt usa o monitor dele
    };

    const QString timerSpec = parser.value(timerOption);
    const QString timerLabel = parser.positionalArguments().join(QLatin1Char(' '));
    if (parser.isSet(timerOption) && Countdown::parseSeconds(timerSpec) < 0) {
        qCritical("islet: duração '%s' não entendida. Exemplos: 10, 10m, 90s, 1h30, 25:00", qPrintable(timerSpec));
        return 2;
    }

    // `islet --settings` / `--toggle` / `--timer` com a ilha já rodando: só pedem a ela.
    if (parser.isSet(settingsOption) || parser.isSet(toggleOption) || parser.isSet(timerOption)) {
        QDBusInterface running(QStringLiteral("org.islet.Islet"), QStringLiteral("/Islet"),
                               QStringLiteral("org.islet.Islet"), QDBusConnection::sessionBus());
        if (running.isValid()) {
            if (parser.isSet(timerOption))
                running.call(QStringLiteral("startTimer"), timerSpec, timerLabel);
            else
                running.call(parser.isSet(settingsOption) ? QStringLiteral("open") : QStringLiteral("toggleHome"));
            return 0;
        }
    }

    QScreen *targetScreen = pickScreen();
    if (forced && !targetScreen) {
        QStringList names;
        for (QScreen *screen : app.screens())
            names << screen->name();
        qCritical("islet: monitor '%s' não encontrado. Disponíveis: %s", qPrintable(forcedName),
                  qPrintable(names.join(QStringLiteral(", "))));
        return 1;
    }

    // Só uma ilha por sessão: uma segunda cópia (por exemplo, rodada à mão com o
    // serviço ligado) sai em silêncio em vez de mostrar duas pílulas.
    if (!QDBusConnection::sessionBus().registerService(QStringLiteral("org.islet.Islet"))) {
        if (parser.isSet(demoOption))
            qWarning("islet: o --demo precisa da ilha parada. Rode: systemctl --user stop islet");
        else
            qWarning("islet: já existe outra instância rodando; saindo.");
        return parser.isSet(demoOption) ? 1 : 0;
    }

    QQmlApplicationEngine engine;
    LayerControl layerControl;
    Config config;
    Countdown countdown;
    engine.rootContext()->setContextProperty(QStringLiteral("countdown"), &countdown);
    engine.rootContext()->setContextProperty(QStringLiteral("config"), &config);
    engine.rootContext()->setContextProperty(QStringLiteral("demoMode"), parser.isSet(demoOption));
    SettingsLauncher settings(&engine, &config, &countdown);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    QDBusConnection::sessionBus().registerObject(QStringLiteral("/Islet"), &settings,
                                                 QDBusConnection::ExportAllInvokables);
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
    if (parser.isSet(settingsOption))
        settings.open();
    if (parser.isSet(timerOption))
        countdown.start(timerSpec, timerLabel);

    // Ao bloquear a tela (ou o monitor apagar/reconectar) o Plasma pode ficar sem
    // nenhuma saída por um instante; o Qt cria uma tela fantasma e a janela da ilha
    // fica presa nela, invisível. Quando as telas mudam, espera assentar (vários
    // sinais seguidos) e recria a janela no monitor certo. O layer-shell só aceita
    // trocar de monitor antes de a janela ser mostrada, por isso o hide/show.
    auto *rescreen = new QTimer(&app);
    rescreen->setSingleShot(true);
    rescreen->setInterval(700);
    QObject::connect(rescreen, &QTimer::timeout, &app, [&]() {
        QScreen *screen = pickScreen();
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

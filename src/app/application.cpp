// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/application.h"

#include "app/doctorprobe.h"
#include "core/focussession.h"
#include "ui/alarmsound.h"
#include "ui/donotdisturb.h"
#include "app/ipcservice.h"
#include "app/layerwindow.h"
#include "app/snapshotrunner.h"
#include "features/demo.h"
#include "features/countdown.h"
#include "settings/accentcolor.h"
#include "settings/autostart.h"
#include "settings/config.h"
#include "settings/motionpreferences.h"
#include "settings/settingspanel.h"
#include "sources/notifications.h"
#include "ui/glyphs.h"

#include <QDateTime>
#include <QDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QScreen>
#include <QStandardPaths>

Application::Application(int &argc, char **argv)
    : m_app(argc, argv)
{
    m_app.setApplicationName(QStringLiteral("islet"));
    // Liga as janelas do Islet à entrada do menu (org.islet.Islet.desktop).
    m_app.setDesktopFileName(QStringLiteral("org.islet.Islet"));
    // Sem isto, fechar a janela (ou escondê-la) encerraria o programa.
    m_app.setQuitOnLastWindowClosed(false);
}

Application::~Application() = default;

int Application::run()
{
    if (const auto exitCode = prepare())
        return *exitCode;
    return start();
}

std::optional<int> Application::prepare()
{
    if (const auto exitCode = m_cli.process(m_app.arguments()))
        return *exitCode;

    // `islet doctor` roda antes da checagem de Wayland: é justamente para quem não consegue
    // subir a ilha e quer saber por quê.
    if (m_cli.doctor()) {
        const auto checks = DoctorReport::build(DoctorProbe::collect());
        fputs(DoctorReport::render(checks).toUtf8().constData(), stdout);
        return DoctorReport::hasFailure(checks) ? 1 : 0;
    }

    // `islet --snapshot`: desenha fora da tela (QT_QPA_PLATFORM=offscreen) com configurações de
    // teste e sem movimento, para os quadros saírem iguais em qualquer máquina.
    if (m_cli.snapshotDir()) {
        QStandardPaths::setTestModeEnabled(true);   // não lê nem grava o islet.conf de quem roda
        qputenv("ISLET_MOTION_SCALE", "0");
        qputenv("ISLET_FAKE_PLAYER", "1");   // faixa fixa no lugar do player de quem roda
    } else if (m_app.platformName() != QLatin1String("wayland")) {
        qCritical("islet: só funciona em sessão Wayland (plataforma atual: %s)",
                  qPrintable(m_app.platformName()));
        return 1;
    }
    m_screenPicker.emplace(m_cli.screen());

    // `islet --settings` / `--toggle` / `--timer` com a ilha já rodando: só pedem a ela.
    if (m_cli.settings() || m_cli.toggle() || m_cli.hasTimer()) {
        const bool asked = m_cli.hasTimer()
            ? IpcService::askRunning(QStringLiteral("startTimer"), {m_cli.timerSpec(), m_cli.timerLabel()})
            : IpcService::askRunning(m_cli.settings() ? QStringLiteral("open") : QStringLiteral("toggleHome"));
        if (asked)
            return 0;
    }

    if (m_cli.snapshotDir())
        return std::nullopt;   // sem tela de verdade, sem pedir nome no barramento
    m_targetScreen = m_screenPicker->pick();
    if (m_screenPicker->isForced() && !m_targetScreen) {
        qCritical("islet: monitor '%s' não encontrado. Disponíveis: %s", qPrintable(m_screenPicker->forcedName()),
                  qPrintable(ScreenPicker::availableNames().join(QStringLiteral(", "))));
        return 1;
    }

    // Só uma ilha por sessão: uma segunda cópia (por exemplo, rodada à mão com o
    // serviço ligado) sai em silêncio em vez de mostrar duas pílulas.
    if (!IpcService::claimName()) {
        if (m_cli.demo())
            qWarning("islet: o --demo precisa da ilha parada. Rode: systemctl --user stop islet");
        else
            qWarning("islet: já existe outra instância rodando; saindo.");
        return m_cli.demo() ? 1 : 0;
    }
    return std::nullopt;
}

int Application::start()
{
    m_engine = std::make_unique<QQmlApplicationEngine>();
    m_config = std::make_unique<Config>();
    m_autostart = std::make_unique<Autostart>();
    m_motion = std::make_unique<MotionPreferences>(m_config.get());
    m_accent = std::make_unique<AccentColor>(m_config.get());
    m_layerWindow = std::make_unique<LayerWindow>(m_config.get(), &*m_screenPicker);
    m_countdown = std::make_unique<Countdown>();
    m_dnd = std::make_unique<DoNotDisturb>();
    // A demo grava em outro arquivo: fechada no meio, ela não deixa um foco para a ilha de verdade.
    const bool demoRun = m_cli.demo() || m_cli.snapshotDir().has_value();
    m_focus = std::make_unique<FocusSession>(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + (demoRun ? QStringLiteral("/focus-demo.json") : QStringLiteral("/focus.json")),
        [] { return QDateTime::currentMSecsSinceEpoch(); });
    connectFocus();
    m_ipc = std::make_unique<IpcService>(m_countdown.get());
    m_settingsPanel = std::make_unique<SettingsPanel>(m_engine.get(), m_config.get());
    QObject::connect(m_ipc.get(), &IpcService::settingsRequested, m_settingsPanel.get(), &SettingsPanel::show);
    if (!m_cli.snapshotDir())
        m_ipc->publish();

    // Os nomes que o QML enxerga. "settings" são os comandos de fora (abrir o painel,
    // atalhos do timer...); "layerControl" é o teclado sob demanda.
    QQmlContext *context = m_engine->rootContext();
    context->setContextProperty(QStringLiteral("countdown"), m_countdown.get());
    context->setContextProperty(QStringLiteral("focusSession"), m_focus.get());   // "focus" já é do Item
    context->setContextProperty(QStringLiteral("config"), m_config.get());
    context->setContextProperty(QStringLiteral("autostart"), m_autostart.get());
    context->setContextProperty(QStringLiteral("motion"), m_motion.get());
    context->setContextProperty(QStringLiteral("accent"), m_accent.get());
    context->setContextProperty(QStringLiteral("demoMode"), m_cli.demo() || m_cli.snapshotDir().has_value());
    context->setContextProperty(QStringLiteral("fixedClock"),
                                m_cli.snapshotDir() ? QStringLiteral("2026-12-11T18:40:00") : QString());
    context->setContextProperty(QStringLiteral("settings"), m_ipc.get());
    context->setContextProperty(QStringLiteral("layerControl"), m_layerWindow.get());
    m_engine->addImageProvider(QStringLiteral("icon"), new IconProvider);   // o engine passa a ser o dono
    m_engine->addImageProvider(QStringLiteral("glyph"), new GlyphProvider);

    m_engine->loadFromModule("Islet", "Main");
    if (m_engine->rootObjects().isEmpty())
        return 1;
    auto *window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
    if (!window) {
        qCritical("islet: o item raiz do QML não é uma janela");
        return 1;
    }

    if (const auto dir = m_cli.snapshotDir()) {
        auto *demo = window->findChild<Demo *>();
        if (!demo) {
            qCritical("islet: não achei a demo no QML");
            return 1;
        }
        demo->takeManualControl();
        m_snapshot = std::make_unique<SnapshotRunner>(window, demo, QDir(*dir));
        QObject::connect(m_snapshot.get(), &SnapshotRunner::finished, &m_app, [this](int code) { m_app.exit(code); });
        window->show();
        m_snapshot->start();
        return m_app.exec();
    }

    m_layerWindow->attach(window, m_targetScreen);
    m_layerWindow->show();
    if (m_cli.settings())
        m_settingsPanel->show();
    if (m_cli.hasTimer())
        m_countdown->start(m_cli.timerSpec(), m_cli.timerLabel());

    return m_app.exec();
}

void Application::connectFocus()
{
    FocusSession *focus = m_focus.get();
    Countdown *countdown = m_countdown.get();
    QObject::connect(focus, &FocusSession::started, countdown, [countdown] {
        countdown->cancel();
        countdown->dismiss();
    });
    QObject::connect(countdown, &Countdown::started, focus, &FocusSession::cancel);
    auto applyConfig = [this] { m_focus->setLongBreakMinutes(m_config->longBreakMinutes()); };
    QObject::connect(m_config.get(), &Config::changed, focus, applyConfig);
    applyConfig();

    // Na demo e no teste visual o foco é só desenho: não cala o sistema nem toca som.
    if (m_cli.demo() || m_cli.snapshotDir())
        return;
    QObject::connect(focus, &FocusSession::silencingChanged, m_dnd.get(), &DoNotDisturb::setActive);
    QObject::connect(focus, &FocusSession::phaseChanged, focus, [] { islet::playAlarm(); });
    m_dnd->setActive(focus->silencing());   // foco que continuou depois de um reinício
}

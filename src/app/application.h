// SPDX-License-Identifier: GPL-3.0-or-later
//
// A ilha inteira: cria os objetos na ordem certa, liga uns aos outros e roda o programa.
#pragma once

#include "app/commandline.h"
#include "app/screenpicker.h"

#include <QGuiApplication>

#include <memory>
#include <optional>

class AccentColor;
class Autostart;
class Config;
class Countdown;
class DoNotDisturb;
class FocusSession;
class IpcService;
class LayerWindow;
class MotionPreferences;
class QQmlApplicationEngine;
class QScreen;
class SettingsPanel;
class SnapshotRunner;

class Application
{
public:
    Application(int &argc, char **argv);
    ~Application();

    // Roda até o fim e devolve o código de saída do programa.
    int run();

private:
    // Tudo o que pode encerrar o programa antes de a ilha existir (sessão errada,
    // argumentos inválidos, pedido a uma ilha que já roda, segunda instância).
    // Devolve o código de saída, ou nullopt se é para seguir.
    std::optional<int> prepare();
    // Cria a ilha, carrega o QML e entra no laço de eventos.
    int start();
    // Um relógio de cada vez, e o silêncio e o som que acompanham o foco.
    void connectFocus();

    QGuiApplication m_app;
    CommandLine m_cli;
    std::optional<ScreenPicker> m_screenPicker;
    QScreen *m_targetScreen = nullptr;

    // Dono de cada peça, na ordem de criação (a destruição é na ordem inversa).
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    std::unique_ptr<Config> m_config;
    std::unique_ptr<Autostart> m_autostart;
    std::unique_ptr<MotionPreferences> m_motion;
    std::unique_ptr<AccentColor> m_accent;
    std::unique_ptr<LayerWindow> m_layerWindow;
    std::unique_ptr<Countdown> m_countdown;
    std::unique_ptr<DoNotDisturb> m_dnd;
    std::unique_ptr<FocusSession> m_focus;
    std::unique_ptr<IpcService> m_ipc;
    std::unique_ptr<SettingsPanel> m_settingsPanel;
    std::unique_ptr<SnapshotRunner> m_snapshot;   // só no --snapshot
};

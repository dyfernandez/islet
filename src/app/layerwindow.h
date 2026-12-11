// SPDX-License-Identifier: GPL-3.0-or-later
//
// Transforma a janela da ilha em uma camada flutuante colada no topo (layer-shell do
// Wayland), cuida de em que monitor ela está e de quando ela pode receber teclado.
#pragma once

#include <QObject>
#include <QTimer>

class Config;
class QQuickWindow;
class QScreen;
class ScreenPicker;

namespace LayerShellQt {
class Window;
}

class LayerWindow : public QObject
{
    Q_OBJECT

public:
    // `screenPicker` decide o monitor (precisa viver mais que este objeto).
    LayerWindow(Config *config, const ScreenPicker *screenPicker, QObject *parent = nullptr);

    // Configura a janela como camada, no monitor `target` (nullptr = o padrão do Qt).
    // Precisa vir antes de show().
    void attach(QQuickWindow *window, QScreen *target);
    void show();

    // Deixa o QML pedir o teclado só quando precisa (campo de resposta). No resto do
    // tempo a ilha nunca recebe teclado, para não roubar o foco de quem você está usando.
    Q_INVOKABLE void setKeyboardFocus(bool wanted);

private:
    void applyLayer();
    void moveToPickedScreen();

    Config *m_config;
    const ScreenPicker *m_screenPicker;
    QQuickWindow *m_window = nullptr;
    LayerShellQt::Window *m_layer = nullptr;
    QTimer m_rescreen;
};

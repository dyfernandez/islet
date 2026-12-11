// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/layerwindow.h"

#include "app/screenpicker.h"
#include "settings/config.h"

#include <QGuiApplication>
#include <QQuickWindow>
#include <QScreen>

#include <LayerShellQt/Window>

LayerWindow::LayerWindow(Config *config, const ScreenPicker *screenPicker, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_screenPicker(screenPicker)
{
    // Ao bloquear a tela (ou o monitor apagar/reconectar) o Plasma pode ficar sem
    // nenhuma saída por um instante; o Qt cria uma tela fantasma e a janela da ilha
    // fica presa nela, invisível. Quando as telas mudam, espera assentar (vários
    // sinais seguidos) e recria a janela no monitor certo.
    m_rescreen.setSingleShot(true);
    m_rescreen.setInterval(700);
    connect(&m_rescreen, &QTimer::timeout, this, &LayerWindow::moveToPickedScreen);
    connect(config, &Config::screenChoiceChanged, &m_rescreen, qOverload<>(&QTimer::start));
    connect(qGuiApp, &QGuiApplication::screenAdded, &m_rescreen, qOverload<>(&QTimer::start));
    connect(qGuiApp, &QGuiApplication::screenRemoved, &m_rescreen, qOverload<>(&QTimer::start));
}

// "Layer-shell" é o protocolo do Wayland que deixa uma janela flutuar sobre tudo, sem
// borda e sem roubar o foco (como barras e painéis). Precisa ser configurado antes de
// mostrar a janela.
void LayerWindow::attach(QQuickWindow *window, QScreen *target)
{
    m_window = window;
    m_layer = LayerShellQt::Window::get(window);
    m_layer->setScope(QStringLiteral("islet"));
    if (target) {
        // O layer-shell tem a própria noção de monitor; a do QWindow não basta.
        window->setScreen(target);
#ifdef ISLET_LAYER_HAS_SETSCREEN
        m_layer->setScreen(target);
#endif
    }
    applyLayer();
    // Vale também em tempo de execução: o painel de configurações pode trocar a camada.
    connect(m_config, &Config::changed, this, &LayerWindow::applyLayer);
    m_layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop));
    m_layer->setMargins(QMargins(0, 0, 0, 0));   // colada no topo: a pílula tem 6 px de folga por dentro, e a borda ativa precisa do pixel 0
    m_layer->setExclusiveZone(-1);               // não empurra outras janelas
    m_layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
}

void LayerWindow::show()
{
    m_window->show();
}

void LayerWindow::setKeyboardFocus(bool wanted)
{
    if (!m_layer)
        return;
    m_layer->setKeyboardInteractivity(wanted ? LayerShellQt::Window::KeyboardInteractivityOnDemand
                                             : LayerShellQt::Window::KeyboardInteractivityNone);
}

// Top fica acima das janelas, mas abaixo de tela cheia; Overlay fica acima de tudo.
void LayerWindow::applyLayer()
{
    m_layer->setLayer(m_config->overFullscreen() ? LayerShellQt::Window::LayerOverlay
                                                 : LayerShellQt::Window::LayerTop);
}

// O layer-shell só aceita trocar de monitor antes de a janela ser mostrada, por isso o hide/show.
void LayerWindow::moveToPickedScreen()
{
    if (!m_window)   // ainda não foi anexada (as telas mudaram durante a partida)
        return;
    QScreen *screen = m_screenPicker->pick();
    if (!screen)
        return;
    qInfo("islet: telas mudaram; movendo a ilha para %s", qPrintable(screen->name()));
    m_window->hide();
    m_window->setScreen(screen);
#ifdef ISLET_LAYER_HAS_SETSCREEN
    m_layer->setScreen(screen);
#endif
    m_window->show();
}

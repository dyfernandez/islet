// SPDX-License-Identifier: GPL-3.0-or-later
//
// A janela do painel de configurações (uma janela normal, criada na primeira vez que
// alguém pede para abrir).
#pragma once

#include <QObject>

class Config;
class QQmlEngine;
class QQuickWindow;

class SettingsPanel : public QObject
{
    Q_OBJECT

public:
    SettingsPanel(QQmlEngine *engine, Config *config, QObject *parent = nullptr);
    ~SettingsPanel() override;

public slots:
    // Abre o painel (e o traz para a frente, se já estava aberto).
    void show();

private:
    QQmlEngine *m_engine;
    Config *m_config;
    QQuickWindow *m_window = nullptr;
};

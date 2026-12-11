// SPDX-License-Identifier: GPL-3.0-or-later
#include "settings/settingspanel.h"

#include "settings/config.h"

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickWindow>

SettingsPanel::SettingsPanel(QQmlEngine *engine, Config *config, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_config(config)
{
}

SettingsPanel::~SettingsPanel()
{
    delete m_window;
}

void SettingsPanel::show()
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

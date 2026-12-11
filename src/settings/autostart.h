// SPDX-License-Identifier: GPL-3.0-or-later
//
// Iniciar com a sessão: liga e desliga o serviço de usuário islet.service (systemd).
#pragma once

#include <QObject>
#include <QString>

class Autostart : public QObject
{
    Q_OBJECT
    // O serviço só existe se foi instalado (cmake --install); sem ele o interruptor some.
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)

public:
    // Pergunta ao systemctl o estado atual (espera até 3 s).
    explicit Autostart(QObject *parent = nullptr);

    bool available() const { return m_available; }
    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);

    struct State {
        bool available = false;
        bool enabled = false;
    };
    // Entende a saída de `systemctl --user is-enabled islet.service`: "enabled", "disabled",
    // "static"... valem como "existe"; vazio e "not-found" querem dizer que não está instalado.
    static State parseIsEnabled(const QString &output);

signals:
    void changed();

private:
    bool m_available = false;
    bool m_enabled = false;
};

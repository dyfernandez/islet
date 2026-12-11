// SPDX-License-Identifier: GPL-3.0-or-later
//
// Transforma o que foi encontrado no sistema (DoctorFacts) numa lista de verificações com
// recado para o usuário; é o cérebro do `islet doctor`, sem tocar em D-Bus nem em arquivos.
#pragma once

#include <QString>
#include <QStringList>

#include <vector>

// O que a sonda achou. -1 em "desconhecido" (não deu para perguntar).
struct DoctorFacts
{
    QString sessionType;             // XDG_SESSION_TYPE ("wayland", "x11"...)
    QString waylandDisplay;          // WAYLAND_DISPLAY
    QString desktop;                 // XDG_CURRENT_DESKTOP
    bool sessionBusConnected = false;
    bool notificationServiceFound = false;   // alguém atende org.freedesktop.Notifications
    bool kdeConnectRunning = false;
    int pairedDevices = -1;
    int mediaPlayers = 0;
    QString serviceState;            // "enabled", "disabled", "not-found"... (systemctl --user is-enabled)
    bool serviceActive = false;
    bool isletRunning = false;       // já existe uma ilha na sessão
};

struct DoctorCheck
{
    enum Level { Ok, Warning, Failure };
    Level level = Ok;
    QString title;                   // o que foi visto
    QString hint;                    // o que fazer (vazio quando está tudo certo)
};

class DoctorReport
{
public:
    static std::vector<DoctorCheck> build(const DoctorFacts &facts);
    // Texto para o terminal ("✔ ...", "! ..." e "✘ ...", com a dica embaixo).
    static QString render(const std::vector<DoctorCheck> &checks);
    // Só falha de verdade (não aviso) faz o `islet doctor` sair com código 1.
    static bool hasFailure(const std::vector<DoctorCheck> &checks);
};

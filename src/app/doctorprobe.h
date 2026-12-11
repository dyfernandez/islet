// SPDX-License-Identifier: GPL-3.0-or-later
//
// Olha o sistema de verdade (variáveis de ambiente, D-Bus, systemctl) e devolve os fatos do
// `islet doctor`; quem interpreta é o DoctorReport (src/core/doctorreport.h).
#pragma once

#include "core/doctorreport.h"

class DoctorProbe
{
public:
    // Só lê: nada é alterado e nenhum dado do celular ou do PC é aberto (os dispositivos do
    // KDE Connect entram apenas como contagem).
    static DoctorFacts collect();
};

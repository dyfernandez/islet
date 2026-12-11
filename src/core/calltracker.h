// SPDX-License-Identifier: GPL-3.0-or-later
//
// Entende o que o celular conta sobre uma chamada da linha: tocando, perdida ou terminada,
// e quem está ligando.
#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class CallTracker : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    enum Kind {
        Ringing,   // está tocando
        Missed,    // foi perdida
        Ended,     // parou de tocar (atendida, recusada ou caiu)
    };
    Q_ENUM(Kind)

    struct Call {
        Kind kind = Ended;
        QString who;      // o que aparece como título: nome, número ou "Número desconhecido"
        QString detail;   // o número, quando o título já é o nome; senão vazio
    };

    explicit CallTracker(QObject *parent = nullptr) : QObject(parent) {}

    // `event` é o do KDE Connect: "callReceived", "missedCall"; qualquer outro quer dizer
    // que parou de tocar. O celular manda "unknown number" quando o número vem oculto e,
    // sem contato salvo, o nome vem igual ao número: cada informação aparece uma vez só.
    static Call interpret(const QString &event, const QString &number, const QString &name);

    // Para o QML: { kind, who, detail }.
    Q_INVOKABLE QVariantMap describe(const QString &event, const QString &number, const QString &name) const;
};

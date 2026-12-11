// SPDX-License-Identifier: GPL-3.0-or-later
//
// Uma resposta em andamento a uma mensagem do celular: quando abre, quando pode ser
// enviada, e quando fecha sozinha (campo esquecido, enviado, clicou fora).
#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class ReplySession : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool active READ active NOTIFY targetChanged)
    // A mensagem sendo respondida, como objeto solto para o QML (vazio se não há resposta).
    Q_PROPERTY(QVariantMap target READ target NOTIFY targetChanged)
    // Mostra "Enviado" um instante.
    Q_PROPERTY(bool sent READ sent NOTIFY sentChanged)

public:
    // Os tempos são ajustáveis só para os testes não esperarem de verdade.
    explicit ReplySession(QObject *parent = nullptr, int focusDelayMs = 120, int idleMs = 60000, int sentMs = 1100);

    bool active() const { return m_active; }
    QVariantMap target() const { return m_target; }
    bool sent() const { return m_sent; }

    // Abre a resposta a `notification`. `windowHasFocus`: a ilha já tinha o foco do teclado?
    Q_INVOKABLE void open(const QVariantMap &notification, bool windowHasFocus);
    Q_INVOKABLE void close();
    // Manda o texto (sem espaços nas pontas). false se não há o que enviar: texto vazio,
    // nenhuma resposta aberta ou mensagem que não aceita resposta.
    Q_INVOKABLE bool send(const QString &text);
    // O usuário digitou: o campo não está esquecido.
    Q_INVOKABLE void touch();
    // Clicar fora: o Plasma tira o foco da ilha e o campo fecha, devolvendo o teclado ao
    // outro programa. (Só vale depois de a ilha ter ganhado o foco uma vez.)
    Q_INVOKABLE void windowActiveChanged(bool windowActive);

signals:
    void targetChanged();
    void sentChanged();
    void opened();                 // a ilha deve parar de recolher e pedir o teclado
    void closed();                 // a ilha deve soltar o teclado e voltar a contar o tempo
    void focusRequested();         // dá o foco ao campo de texto (um instante depois de abrir)
    void sendRequested(const QString &device, const QString &id, const QString &text);

private:
    bool m_active = false;
    bool m_sent = false;
    bool m_hadFocus = false;
    QVariantMap m_target;
    QTimer m_focusTimer;   // dá tempo da ilha aparecer antes de pedir o foco
    QTimer m_idleTimer;    // esqueceu o campo aberto: solta o teclado
    QTimer m_sentTimer;    // fecha depois de mostrar "Enviado"
};

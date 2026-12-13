// SPDX-License-Identifier: GPL-3.0-or-later
//
// Decide quando a ilha abre, expande e recolhe: o Início, o player expandido, o "espiar" quando
// a faixa muda e o que o mouse em cima faz. Não desenha nada; só guarda o estado e os tempos.
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class IslandCoordinator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Estado (só a própria classe muda; o QML pede por métodos).
    Q_PROPERTY(bool homeOpen READ homeOpen NOTIFY homeOpenChanged)
    Q_PROPERTY(bool expanded READ expanded NOTIFY expandedChanged)
    Q_PROPERTY(bool volumeMode READ volumeMode NOTIFY volumeModeChanged)
    Q_PROPERTY(bool historyOpen READ historyOpen NOTIFY historyOpenChanged)
    Q_PROPERTY(bool customTimerOpen READ customTimerOpen NOTIFY customTimerOpenChanged)
    // Qual linha de opções está aberta no Início: "", "timer" ou "focus".
    Q_PROPERTY(QString homeSection READ homeSection NOTIFY homeSectionChanged)
    // O que a ilha sabe do mundo (o QML liga cada um ao que for dele).
    Q_PROPERTY(bool hovering READ hovering WRITE setHovering NOTIFY inputsChanged)         // mouse na pílula
    Q_PROPERTY(bool edgeHovering READ edgeHovering WRITE setEdgeHovering NOTIFY inputsChanged) // mouse na borda ativa
    Q_PROPERTY(bool notifying READ notifying WRITE setNotifying NOTIFY inputsChanged)
    Q_PROPERTY(bool timerAlert READ timerAlert WRITE setTimerAlert NOTIFY inputsChanged)
    Q_PROPERTY(bool replyActive READ replyActive WRITE setReplyActive NOTIFY inputsChanged)

public:
    // `timeScale` encurta todos os tempos (os testes usam 0,05 para não esperar de verdade).
    explicit IslandCoordinator(QObject *parent = nullptr, double timeScale = 1.0);

    bool homeOpen() const { return m_homeOpen; }
    bool expanded() const { return m_expanded; }
    bool volumeMode() const { return m_volumeMode; }
    bool historyOpen() const { return m_historyOpen; }
    bool customTimerOpen() const { return m_customTimerOpen; }
    QString homeSection() const { return m_homeSection; }
    bool hovering() const { return m_hovering; }
    bool edgeHovering() const { return m_edgeHovering; }
    bool notifying() const { return m_notifying; }
    bool timerAlert() const { return m_timerAlert; }
    bool replyActive() const { return m_replyActive; }

    void setHovering(bool v);
    void setEdgeHovering(bool v);
    void setNotifying(bool v);
    void setTimerAlert(bool v) { set(m_timerAlert, v); }
    void setReplyActive(bool v) { set(m_replyActive, v); }

    // ---- Início ----
    // Abre o Início (some se há aviso ou o timer terminou). Com o mouse longe, fecha em 5 s.
    Q_INVOKABLE void openHome();
    Q_INVOKABLE void closeHome();
    Q_INVOKABLE void toggleHome();
    Q_INVOKABLE void openCustomTimer();
    Q_INVOKABLE void closeCustomTimer();
    Q_INVOKABLE void toggleHomeSection(const QString &section);

    // ---- Player expandido ----
    Q_INVOKABLE void setExpanded(bool expanded);
    Q_INVOKABLE void toggleVolumeMode();
    Q_INVOKABLE void openHistory() { set(m_historyOpen, true, &IslandCoordinator::historyOpenChanged); }

    // ---- Eventos que vêm de fora ----
    // O mouse entrou ou saiu da pílula. `restOnly`: está na cápsula de repouso (que abre o Início).
    Q_INVOKABLE void pillHoverChanged(bool hovered, bool restOnly);
    Q_INVOKABLE void edgeHoverChanged(bool hovered);
    Q_INVOKABLE void pillClicked(bool restOnly);
    // O player mudou: alguém tocando (ou não) e o título. Faixa nova abre a ilha um instante.
    Q_INVOKABLE void playerChanged(bool hasPlayer, const QString &title);
    // A lista de avisos recentes mudou de tamanho.
    Q_INVOKABLE void historyCountChanged(int count, bool hasPlayer);
    Q_INVOKABLE void timerFinished();
    Q_INVOKABLE void replyOpened();
    Q_INVOKABLE void replyClosed();

signals:
    void homeOpenChanged();
    void expandedChanged();
    void volumeModeChanged();
    void historyOpenChanged();
    void customTimerOpenChanged();
    void homeSectionChanged();
    void inputsChanged();
    // O campo de custom timer fechou: devolver o teclado.
    void customTimerClosed();
    // A ilha recolheu com uma resposta aberta e nenhum aviso: fechar a resposta.
    void replyCloseRequested();

private:
    void set(bool &field, bool value, void (IslandCoordinator::*signal)() = &IslandCoordinator::inputsChanged);
    int ms(int base) const { return qMax(1, int(base * m_scale)); }
    void startCollapse(int baseMs);

    double m_scale;
    bool m_homeOpen = false, m_expanded = false, m_volumeMode = false, m_historyOpen = false;
    bool m_customTimerOpen = false;
    bool m_hovering = false, m_edgeHovering = false, m_notifying = false, m_timerAlert = false, m_replyActive = false;
    QString m_lastTitle;
    QString m_homeSection;

    QTimer m_homeClose;   // fecha o Início sozinho
    QTimer m_edge;        // mouse parado na borda: abre o Início
    QTimer m_expand;      // mouse parado na pílula: expande
    QTimer m_collapse;    // mouse fora: recolhe
};

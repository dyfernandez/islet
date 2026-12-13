// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/islandcoordinator.h"

IslandCoordinator::IslandCoordinator(QObject *parent, double timeScale)
    : QObject(parent)
    , m_scale(timeScale)
{
    for (QTimer *t : {&m_homeClose, &m_edge, &m_expand, &m_collapse})
        t->setSingleShot(true);
    m_edge.setInterval(ms(250));      // só passar por ali não abre
    m_expand.setInterval(ms(1000));

    connect(&m_homeClose, &QTimer::timeout, this, [this] {
        // Com o mouse em cima (ou digitando um timer), o Início continua aberto.
        if (m_hovering || m_edgeHovering || m_customTimerOpen)
            m_homeClose.start();
        else
            closeHome();
    });
    connect(&m_edge, &QTimer::timeout, this, &IslandCoordinator::openHome);
    connect(&m_expand, &QTimer::timeout, this, [this] {
        if (m_hovering && !m_timerAlert)
            setExpanded(true);
    });
    connect(&m_collapse, &QTimer::timeout, this, [this] {
        if (!m_hovering && !m_replyActive)
            setExpanded(false);
    });
}

void IslandCoordinator::set(bool &field, bool value, void (IslandCoordinator::*signal)())
{
    if (field == value)
        return;
    field = value;
    emit (this->*signal)();
}

void IslandCoordinator::setHovering(bool v) { set(m_hovering, v); }
void IslandCoordinator::setEdgeHovering(bool v) { set(m_edgeHovering, v); }

void IslandCoordinator::setNotifying(bool v)
{
    if (m_notifying == v)
        return;
    m_notifying = v;
    emit inputsChanged();
    if (v)
        closeHome();   // um aviso passa na frente do Início
}

void IslandCoordinator::startCollapse(int baseMs)
{
    m_collapse.start(ms(baseMs));
}

void IslandCoordinator::openHome()
{
    if (m_notifying || m_timerAlert)
        return;
    setExpanded(false);
    set(m_homeOpen, true, &IslandCoordinator::homeOpenChanged);
    // Aberto por comando com o mouse longe: fecha sozinho em 5 s. Com o mouse em cima,
    // a contagem se renova até ele sair.
    m_homeClose.start(ms(5000));
}

void IslandCoordinator::closeHome()
{
    set(m_homeOpen, false, &IslandCoordinator::homeOpenChanged);
    m_homeClose.stop();
    if (m_customTimerOpen)
        closeCustomTimer();
    if (!m_homeSection.isEmpty()) {
        m_homeSection.clear();
        emit homeSectionChanged();
    }
}

void IslandCoordinator::toggleHome()
{
    if (m_homeOpen)
        closeHome();
    else
        openHome();
}

void IslandCoordinator::openCustomTimer() { set(m_customTimerOpen, true, &IslandCoordinator::customTimerOpenChanged); }

void IslandCoordinator::closeCustomTimer()
{
    set(m_customTimerOpen, false, &IslandCoordinator::customTimerOpenChanged);
    emit customTimerClosed();
}

void IslandCoordinator::setExpanded(bool expanded)
{
    if (m_expanded == expanded)
        return;
    m_expanded = expanded;
    emit expandedChanged();
    if (!expanded) {
        set(m_volumeMode, false, &IslandCoordinator::volumeModeChanged);
        set(m_historyOpen, false, &IslandCoordinator::historyOpenChanged);
        if (!m_notifying && m_replyActive)
            emit replyCloseRequested();
    }
}

void IslandCoordinator::toggleVolumeMode()
{
    set(m_volumeMode, !m_volumeMode, &IslandCoordinator::volumeModeChanged);
}

void IslandCoordinator::pillHoverChanged(bool hovered, bool restOnly)
{
    setHovering(hovered);
    // Início aberto: o mouse em cima o mantém aberto; ao sair, fecha em 1 s.
    if (m_homeOpen) {
        if (hovered)
            m_homeClose.stop();
        else
            m_homeClose.start(ms(1000));
        return;
    }
    // Cápsula de repouso: o mouse em cima abre o Início.
    if (restOnly) {
        if (hovered)
            m_edge.start();
        else
            m_edge.stop();
        return;
    }
    if (hovered) {
        m_collapse.stop();
        if (!m_expanded)
            m_expand.start();
    } else {
        m_expand.stop();   // passou o mouse rápido: não expande
        if (m_expanded)
            startCollapse(1000);
    }
}

void IslandCoordinator::edgeHoverChanged(bool hovered)
{
    setEdgeHovering(hovered);
    if (hovered) {
        m_edge.start();
        m_homeClose.stop();
    } else {
        m_edge.stop();
        if (m_homeOpen)
            m_homeClose.start(ms(1000));
    }
}

void IslandCoordinator::pillClicked(bool restOnly)
{
    if (restOnly)
        openHome();
    else if (!m_homeOpen && !m_timerAlert)
        setExpanded(!m_expanded);
}

void IslandCoordinator::playerChanged(bool hasPlayer, const QString &title)
{
    if (!hasPlayer) {
        setExpanded(false);
        m_lastTitle.clear();   // quando algo voltar a tocar, a ilha "espia" de novo
    } else if (title != m_lastTitle) {
        m_lastTitle = title;
        // Espiar é o evento de menor prioridade: não abre por cima de um aviso, de uma
        // chamada, do Início ou de uma resposta em andamento.
        if (!m_notifying && !m_homeOpen && !m_timerAlert && !m_replyActive) {
            setExpanded(true);
            startCollapse(4000);   // fica 4 s se ninguém mexer
        }
    }
}

void IslandCoordinator::historyCountChanged(int count, bool hasPlayer)
{
    if (count <= 1)
        set(m_historyOpen, false, &IslandCoordinator::historyOpenChanged);
    if (count == 0 && !hasPlayer && !m_replyActive)
        setExpanded(false);
}

void IslandCoordinator::timerFinished()
{
    closeHome();
    closeCustomTimer();
    setExpanded(false);
}

void IslandCoordinator::replyOpened() { m_collapse.stop(); }

void IslandCoordinator::replyClosed()
{
    if (!m_notifying && m_expanded && !m_hovering)
        startCollapse(1000);
}

void IslandCoordinator::toggleHomeSection(const QString &section)
{
    if (m_customTimerOpen)
        closeCustomTimer();
    m_homeSection = m_homeSection == section ? QString() : section;
    emit homeSectionChanged();
}

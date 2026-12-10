// SPDX-License-Identifier: GPL-3.0-or-later
//
// Define em que parte da janela os cliques são aceitos.
//
// A janela da ilha é maior que a pílula (para ter espaço de animação). A parte
// transparente não pode bloquear cliques nos apps de baixo, então só o retângulo
// da pílula recebe entrada. Uso no QML:  InputMask { window: root; rect: pillRect }

#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QRect>
#include <QRectF>
#include <QRegion>
#include <QtQml/qqmlregistration.h>

class InputMask : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    Q_PROPERTY(QRectF rect READ rect WRITE setRect NOTIFY rectChanged)
    // Segunda região que também aceita o mouse (a faixa da borda ativa, no topo).
    Q_PROPERTY(QRectF extraRect READ extraRect WRITE setExtraRect NOTIFY extraRectChanged)

public:
    using QObject::QObject;

    QQuickWindow *window() const { return m_window; }
    void setWindow(QQuickWindow *window)
    {
        if (m_window == window)
            return;
        m_window = window;
        emit windowChanged();
        apply();
    }

    QRectF rect() const { return m_rect; }
    void setRect(const QRectF &rect)
    {
        if (m_rect == rect)
            return;
        m_rect = rect;
        emit rectChanged();
        apply();
    }

    QRectF extraRect() const { return m_extra; }
    void setExtraRect(const QRectF &rect)
    {
        if (m_extra == rect)
            return;
        m_extra = rect;
        emit extraRectChanged();
        apply();
    }

signals:
    void windowChanged();
    void rectChanged();
    void extraRectChanged();

private:
    void apply()
    {
        if (!m_window)
            return;
        QRect r = m_rect.toAlignedRect();
        // Uma máscara vazia significa "sem máscara" (janela inteira), o oposto do
        // que queremos quando a pílula está escondida. Usamos 1x1 px no canto.
        if (r.isEmpty())
            r = QRect(0, 0, 1, 1);
        QRegion region(r);
        const QRect extra = m_extra.toAlignedRect();
        if (!extra.isEmpty())
            region += extra;
        m_window->setMask(region);
    }

    QQuickWindow *m_window = nullptr;
    QRectF m_rect;
    QRectF m_extra;
};

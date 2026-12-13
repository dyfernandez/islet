// SPDX-License-Identifier: GPL-3.0-or-later
//
// Tira a cor dominante da capa que já está desenhada na tela (nada é baixado de novo).
#pragma once

#include <QColor>
#include <QImage>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class CoverSampler : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QColor color READ color NOTIFY changed)
    Q_PROPERTY(bool hasColor READ hasColor NOTIFY changed)

public:
    using QObject::QObject;

    QColor color() const { return m_color; }
    bool hasColor() const { return m_color.isValid(); }

    // Inválida se a capa for cinza ou quase preta: aí não há contorno.
    static QColor dominant(const QImage &image);
    Q_INVOKABLE void sample(const QImage &image);
    Q_INVOKABLE void clear() { sample(QImage()); }   // faixa sem capa: sem contorno

signals:
    void changed();

private:
    QColor m_color;
};

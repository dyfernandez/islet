// SPDX-License-Identifier: GPL-3.0-or-later
//
// A cor de destaque do Plasma, já ajustada para a ilha: uma para botões com texto branco e outra
// para traços e texto sobre o preto. Sem cor no Plasma (ou desligado), valem os azuis da ilha.
#pragma once

#include <QColor>
#include <QObject>
#include <QString>

class Config;

class AccentColor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor fill READ fill NOTIFY changed)
    Q_PROPERTY(QColor line READ line NOTIFY changed)

public:
    struct Pair { QColor fill; QColor line; };

    explicit AccentColor(Config *config, QObject *parent = nullptr);

    QColor fill() const { return m_pair.fill; }
    QColor line() const { return m_pair.line; }

    static QColor parse(const QString &kdeValue);    // "r,g,b"; inválida se não entender
    static QColor fromKdeglobals(const QString &path);   // [General] AccentColor do arquivo
    static QColor forFill(const QColor &color);      // contraste >= 4,5 com branco
    static QColor onBlack(const QColor &color);      // contraste >= 3 sobre preto
    static Pair pick(const QColor &accent);          // accent inválida: os azuis de sempre

signals:
    void changed();

private:
    void refresh();

    Config *m_config;
    QColor m_accent;   // o que o Plasma tem
    Pair m_pair;
};

// SPDX-License-Identifier: GPL-3.0-or-later
//
// As notificações adiadas: guarda por 1 h e devolve. Só na memória, para não gravar texto de
// mensagem em disco.
#pragma once

#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

class SnoozeBox : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    static constexpr qint64 kDelayMs = 3'600'000;
    static constexpr int kMax = 10;

    explicit SnoozeBox(QObject *parent = nullptr);
    SnoozeBox(std::function<qint64()> clock, QObject *parent = nullptr);

    Q_INVOKABLE bool add(const QVariantMap &notification);   // false: já há kMax
    Q_INVOKABLE void removeByPhoneId(const QString &phoneId);
    // Chegou texto novo na mesma notificação do celular: o adiado ficou velho.
    Q_INVOKABLE void supersede(const QVariantMap &notification);
    void onTick();

signals:
    void due(const QVariantMap &notification);

private:
    struct Item { qint64 at; QVariantMap notification; };

    std::function<qint64()> m_clock;
    QList<Item> m_items;   // na ordem em que foram adiadas, que é a ordem em que vencem
    QTimer m_ticker;
};

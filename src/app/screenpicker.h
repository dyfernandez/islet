// SPDX-License-Identifier: GPL-3.0-or-later
//
// Decide em que monitor a ilha aparece.
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <optional>

class QScreen;

class ScreenPicker
{
public:
    // `forcedName`: o monitor pedido com --screen (sem valor = sem pedido).
    explicit ScreenPicker(std::optional<QString> forcedName = std::nullopt);

    bool isForced() const { return m_forced.has_value(); }
    QString forcedName() const { return m_forced.value_or(QString()); }

    // Ordem: --screen, o monitor escolhido no painel, o principal do KDE. nullptr se
    // nenhum casar (com --screen, quer dizer "monitor não encontrado"; sem, o Qt usa o padrão).
    QScreen *pick() const;

    // Nomes dos monitores ligados, para a mensagem de erro do --screen.
    static QStringList availableNames();

    // O monitor principal do KDE (o ligado com menor número de prioridade), a partir da
    // saída JSON do `kscreen-doctor -j`. Vazio se não houver nenhum ligado.
    static QString primaryFromKscreenJson(const QByteArray &json);

private:
    static QScreen *findByName(const QString &name);
    // Pergunta ao KDE (o Qt não sabe isso sozinho no Wayland). Vazio se o kscreen-doctor falhar.
    static QString kdePrimaryOutputName();

    std::optional<QString> m_forced;
};

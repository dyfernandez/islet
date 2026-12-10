// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QSettings>
#include <QStringList>

// Configuração do usuário em ~/.config/islet/islet.conf (formato INI):
//
//   [Filter]
//   IgnoredApps=Home Assistant, Outro App
//   IgnoredTitles=Updating sensors
//
// IgnoredApps compara o nome do app inteiro; IgnoredTitles procura o trecho no título.
// Nos dois, maiúsculas e minúsculas não importam. O arquivo é relido a cada
// notificação, então editar à mão não exige reiniciar a ilha. O painel de
// configurações (engrenagem na ilha) lê e grava por aqui.
class Config : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList ignoredApps READ ignoredApps WRITE setIgnoredApps NOTIFY changed)
    Q_PROPERTY(QStringList ignoredTitles READ ignoredTitles WRITE setIgnoredTitles NOTIFY changed)
    Q_PROPERTY(QString filePath READ filePath CONSTANT)
public:
    explicit Config(QObject *parent = nullptr);

    QStringList ignoredApps();
    void setIgnoredApps(const QStringList &apps);
    QStringList ignoredTitles();
    void setIgnoredTitles(const QStringList &titles);
    QString filePath() const;

    Q_INVOKABLE bool isIgnored(const QString &app, const QString &title);
    // Relê o arquivo (o painel chama ao abrir, caso ele tenha sido editado à mão).
    Q_INVOKABLE void reload();

signals:
    void changed();

private:
    QStringList readList(const QString &key);
    void writeList(const QString &key, const QStringList &items);

    QSettings m_settings;
};

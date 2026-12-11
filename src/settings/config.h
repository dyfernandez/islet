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
    // Como abrir o início: "edge" (borda ativa), "rest" (pílula de repouso) ou "command" (islet --toggle).
    Q_PROPERTY(QString homeTrigger READ homeTrigger WRITE setHomeTrigger NOTIFY changed)
    Q_PROPERTY(bool homeClock READ homeClock WRITE setHomeClock NOTIFY changed)
    Q_PROPERTY(bool homeBattery READ homeBattery WRITE setHomeBattery NOTIFY changed)
    // Mostrar a ilha por cima de janelas em tela cheia (camada Overlay em vez de Top).
    Q_PROPERTY(bool overFullscreen READ overFullscreen WRITE setOverFullscreen NOTIFY changed)
    // Iniciar com a sessão: liga e desliga o serviço de usuário islet.service.
    Q_PROPERTY(bool autostartAvailable READ autostartAvailable CONSTANT)
    Q_PROPERTY(bool autostart READ autostart WRITE setAutostart NOTIFY autostartChanged)
    Q_PROPERTY(bool homeTimers READ homeTimers WRITE setHomeTimers NOTIFY changed)
    Q_PROPERTY(bool homeNowPlaying READ homeNowPlaying WRITE setHomeNowPlaying NOTIFY changed)
    // Velocidade das animações do Plasma (Configurações do Sistema > Animações; 0 = sem animação).
    Q_PROPERTY(qreal motionScale READ motionScale CONSTANT)
    // Movimento reduzido: o Plasma sem animações, ou [Motion] Reduce=true no islet.conf.
    // Lidos ao iniciar; mudar exige reiniciar a ilha.
    Q_PROPERTY(bool reduceMotion READ reduceMotion NOTIFY changed)
    // A escolha do usuário (interruptor do painel); reduceMotion também fica ligado se o
    // Plasma estiver com as animações desligadas.
    Q_PROPERTY(bool reduceMotionSetting READ reduceMotionSetting WRITE setReduceMotionSetting NOTIFY changed)
    // Monitor escolhido no painel ("" = o principal do KDE).
    Q_PROPERTY(QString screenChoice READ screenChoice WRITE setScreenChoice NOTIFY changed)
public:
    explicit Config(QObject *parent = nullptr);

    QStringList ignoredApps();
    void setIgnoredApps(const QStringList &apps);
    QStringList ignoredTitles();
    void setIgnoredTitles(const QStringList &titles);
    QString filePath() const;
    QString homeTrigger();
    void setHomeTrigger(const QString &trigger);
    bool homeClock() { return readBool(QStringLiteral("Home/Clock"), true); }
    void setHomeClock(bool on) { writeBool(QStringLiteral("Home/Clock"), on); }
    bool homeBattery() { return readBool(QStringLiteral("Home/Battery"), true); }
    void setHomeBattery(bool on) { writeBool(QStringLiteral("Home/Battery"), on); }
    bool overFullscreen() { return readBool(QStringLiteral("Display/OverFullscreen"), true); }
    void setOverFullscreen(bool on) { writeBool(QStringLiteral("Display/OverFullscreen"), on); }
    bool autostartAvailable() const { return m_autostartAvailable; }
    bool autostart() const { return m_autostart; }
    void setAutostart(bool on);
    bool reduceMotionSetting() { return readBool(QStringLiteral("Motion/Reduce"), false); }
    void setReduceMotionSetting(bool on);
    QString screenChoice() { return m_settings.value(QStringLiteral("Display/Screen")).toString(); }
    void setScreenChoice(const QString &name);
    // Nomes dos monitores ligados agora, para o painel.
    Q_INVOKABLE QStringList screenNames() const;
    bool homeTimers() { return readBool(QStringLiteral("Home/Timers"), true); }
    void setHomeTimers(bool on) { writeBool(QStringLiteral("Home/Timers"), on); }
    bool homeNowPlaying() { return readBool(QStringLiteral("Home/NowPlaying"), true); }
    void setHomeNowPlaying(bool on) { writeBool(QStringLiteral("Home/NowPlaying"), on); }
    qreal motionScale() const { return m_motionScale; }
    bool reduceMotion() const { return m_reduceMotion; }

    Q_INVOKABLE bool isIgnored(const QString &app, const QString &title);
    // Relê o arquivo (o painel chama ao abrir, caso ele tenha sido editado à mão).
    Q_INVOKABLE void reload();

signals:
    void changed();
    void autostartChanged();
    void screenChoiceChanged();   // só este move a janela

private:
    QStringList readList(const QString &key);
    void writeList(const QString &key, const QStringList &items);
    bool readBool(const QString &key, bool fallback);
    void writeBool(const QString &key, bool value);

    QSettings m_settings;
    qreal m_motionScale = 1.0;
    bool m_autostartAvailable = false;
    bool m_autostart = false;
    bool m_reduceMotion = false;
};

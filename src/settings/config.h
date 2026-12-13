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
    // Respostas prontas da tela de resposta ([Replies] Quick). Enquanto o usuário não mexe, valem as
    // de fábrica (QuickReplies::defaults); se ele esvazia a lista, não há botões.
    Q_PROPERTY(QStringList quickReplies READ quickReplies WRITE setQuickReplies NOTIFY changed)
    // Pessoas importantes ([VIP] Names): abrem a ilha mesmo em Não Perturbe ou foco.
    Q_PROPERTY(QStringList vipNames READ vipNames WRITE setVipNames NOTIFY changed)
    // Modo foco: a pausa longa (10, 15 ou 30 min) e o que foi usado por último no Início.
    Q_PROPERTY(int longBreakMinutes READ longBreakMinutes WRITE setLongBreakMinutes NOTIFY changed)
    Q_PROPERTY(QString lastFocusPreset READ lastFocusPreset WRITE setLastFocusPreset NOTIFY changed)
    Q_PROPERTY(int lastTimerSeconds READ lastTimerSeconds WRITE setLastTimerSeconds NOTIFY changed)
    // Gestos sobre a ilha (rolar, clique do meio, arrastar para baixo).
    Q_PROPERTY(bool gestures READ gestures WRITE setGestures NOTIFY changed)
    // Usar a cor de destaque do Plasma nos botões e anéis.
    Q_PROPERTY(bool plasmaAccent READ plasmaAccent WRITE setPlasmaAccent NOTIFY changed)
    // Contorno do player na cor da capa.
    Q_PROPERTY(bool coverOutline READ coverOutline WRITE setCoverOutline NOTIFY changed)
    Q_PROPERTY(QString filePath READ filePath CONSTANT)
    // Como abrir o início: "edge" (borda ativa), "rest" (pílula de repouso) ou "command" (islet --toggle).
    Q_PROPERTY(QString homeTrigger READ homeTrigger WRITE setHomeTrigger NOTIFY changed)
    Q_PROPERTY(bool homeClock READ homeClock WRITE setHomeClock NOTIFY changed)
    Q_PROPERTY(bool homeBattery READ homeBattery WRITE setHomeBattery NOTIFY changed)
    // Mostrar a ilha por cima de janelas em tela cheia (camada Overlay em vez de Top).
    Q_PROPERTY(bool overFullscreen READ overFullscreen WRITE setOverFullscreen NOTIFY changed)
    Q_PROPERTY(bool homeTimers READ homeTimers WRITE setHomeTimers NOTIFY changed)
    Q_PROPERTY(bool homeNowPlaying READ homeNowPlaying WRITE setHomeNowPlaying NOTIFY changed)
    // A escolha do usuário (interruptor do painel). Quanto movimento a interface tem de
    // fato (com a velocidade das animações do Plasma) está no MotionPreferences.
    Q_PROPERTY(bool reduceMotionSetting READ reduceMotionSetting WRITE setReduceMotionSetting NOTIFY changed)
    // Monitor escolhido no painel ("" = o principal do KDE).
    Q_PROPERTY(QString screenChoice READ screenChoice WRITE setScreenChoice NOTIFY changed)
public:
    explicit Config(QObject *parent = nullptr);

    QStringList ignoredApps();
    void setIgnoredApps(const QStringList &apps);
    QStringList ignoredTitles();
    void setIgnoredTitles(const QStringList &titles);
    QStringList quickReplies();
    void setQuickReplies(const QStringList &replies);
    Q_INVOKABLE void resetQuickReplies();
    int longBreakMinutes();
    void setLongBreakMinutes(int minutes);
    QString lastFocusPreset();
    void setLastFocusPreset(const QString &preset);
    int lastTimerSeconds();
    void setLastTimerSeconds(int seconds);
    bool gestures() { return readBool(QStringLiteral("Gestures/Enabled"), true); }
    void setGestures(bool on) { writeBool(QStringLiteral("Gestures/Enabled"), on); }
    bool plasmaAccent() { return readBool(QStringLiteral("Display/PlasmaAccent"), true); }
    void setPlasmaAccent(bool on) { writeBool(QStringLiteral("Display/PlasmaAccent"), on); }
    bool coverOutline() { return readBool(QStringLiteral("Display/CoverOutline"), true); }
    void setCoverOutline(bool on) { writeBool(QStringLiteral("Display/CoverOutline"), on); }
    QStringList vipNames();
    void setVipNames(const QStringList &names);
    QString filePath() const;
    QString homeTrigger();
    void setHomeTrigger(const QString &trigger);
    bool homeClock() { return readBool(QStringLiteral("Home/Clock"), true); }
    void setHomeClock(bool on) { writeBool(QStringLiteral("Home/Clock"), on); }
    bool homeBattery() { return readBool(QStringLiteral("Home/Battery"), true); }
    void setHomeBattery(bool on) { writeBool(QStringLiteral("Home/Battery"), on); }
    bool overFullscreen() { return readBool(QStringLiteral("Display/OverFullscreen"), true); }
    void setOverFullscreen(bool on) { writeBool(QStringLiteral("Display/OverFullscreen"), on); }
    bool reduceMotionSetting() { return readBool(QStringLiteral("Motion/Reduce"), false); }
    void setReduceMotionSetting(bool on) { writeBool(QStringLiteral("Motion/Reduce"), on); }
    QString screenChoice() { return m_settings.value(QStringLiteral("Display/Screen")).toString(); }
    void setScreenChoice(const QString &name);
    // Nomes dos monitores ligados agora, para o painel.
    Q_INVOKABLE QStringList screenNames() const;
    bool homeTimers() { return readBool(QStringLiteral("Home/Timers"), true); }
    void setHomeTimers(bool on) { writeBool(QStringLiteral("Home/Timers"), on); }
    bool homeNowPlaying() { return readBool(QStringLiteral("Home/NowPlaying"), true); }
    void setHomeNowPlaying(bool on) { writeBool(QStringLiteral("Home/NowPlaying"), on); }

    // Primeira execução: devolve true uma única vez (e anota no arquivo), para a ilha dar as
    // boas-vindas. A pílula fica escondida sem nada tocando, então quem acabou de instalar
    // precisa saber que ela está rodando.
    Q_INVOKABLE bool takeWelcome();

    Q_INVOKABLE bool isIgnored(const QString &app, const QString &title);
    // O aviso é de uma pessoa importante? (regra em core/viplist.h)
    Q_INVOKABLE bool isVip(const QString &title, const QString &body);
    // Relê o arquivo (o painel chama ao abrir, caso ele tenha sido editado à mão).
    Q_INVOKABLE void reload();

signals:
    void changed();
    void screenChoiceChanged();   // só este move a janela

private:
    QStringList readList(const QString &key);
    void writeList(const QString &key, const QStringList &items);
    bool readBool(const QString &key, bool fallback);
    void writeBool(const QString &key, bool value);

    QSettings m_settings;
};

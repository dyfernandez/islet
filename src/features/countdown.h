// SPDX-License-Identifier: GPL-3.0-or-later
//
// O timer do Islet: um só por vez, que sobrevive a reiniciar a ilha (grava o
// horário de fim em ~/.local/share/islet/timer.json).
#pragma once

#include <QObject>
#include <QTimer>

class Countdown : public QObject
{
    Q_OBJECT
    // Rodando ou pausado (ainda não terminou).
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY changed)
    Q_PROPERTY(QString label READ label NOTIFY changed)
    Q_PROPERTY(qint64 durationMs READ durationMs NOTIFY changed)
    Q_PROPERTY(QString endsAtText READ endsAtText NOTIFY changed)
    Q_PROPERTY(qint64 remainingMs READ remainingMs NOTIFY tick)

public:
    explicit Countdown(QObject *parent = nullptr);

    bool active() const { return m_state == Running || m_state == Paused; }
    bool paused() const { return m_state == Paused; }
    bool finished() const { return m_state == Finished; }
    QString label() const { return m_label; }
    qint64 durationMs() const { return m_durationMs; }
    QString endsAtText() const;
    qint64 remainingMs() const;

    // "10", "10m", "90s", "1h30m", "1h30", "25:00" (minutos:segundos). -1 se não entender.
    Q_INVOKABLE static int parseSeconds(const QString &text);

    // Começa um timer (substitui o atual). false se o texto não for uma duração válida.
    Q_INVOKABLE bool start(const QString &spec, const QString &label = QString());
    Q_INVOKABLE void startSeconds(int seconds, const QString &label = QString());
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void cancel();
    // Fecha o aviso de "acabou".
    Q_INVOKABLE void dismiss();
    // "+5 min": um timer novo com o mesmo nome.
    Q_INVOKABLE void snooze(int seconds);

signals:
    void changed();
    void tick();
    void started();       // um timer novo começou (o foco, se havia, sai da frente)
    void finishedNow();   // acabou agora (não emitido ao carregar um timer já terminado)

private:
    enum State { Idle, Running, Paused, Finished };

    void onTick();
    void finish(bool playSound);
    void setState(State state);
    void save() const;
    void load();
    static QString stateFile();

    State m_state = Idle;
    qint64 m_endMs = 0;           // fim (relógio de parede), quando rodando
    qint64 m_remainingMs = 0;     // quanto faltava, quando pausado
    qint64 m_durationMs = 0;
    QString m_label;
    QTimer m_ticker;
};

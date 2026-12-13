// SPDX-License-Identifier: GPL-3.0-or-later
//
// Os ciclos do modo foco (trabalho, pausa, 4 vezes, pausa longa): em que fase está, quanto
// falta e quando a ilha deve ficar em silêncio. Sobrevive a um reinício pelo arquivo de estado.
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class FocusSession : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("criado pelo Application (contexto focusSession)")
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(bool silencing READ silencing NOTIFY changed)
    Q_PROPERTY(QString label READ label NOTIFY changed)
    Q_PROPERTY(QString preset READ preset NOTIFY changed)
    Q_PROPERTY(qint64 durationMs READ durationMs NOTIFY changed)
    Q_PROPERTY(qint64 remainingMs READ remainingMs NOTIFY tick)

public:
    enum Phase { Idle, Work, Break, LongBreak };
    Q_ENUM(Phase)
    static constexpr int kCycles = 4;
    static constexpr qint64 kOverdueMs = 60'000;   // atraso maior que isto: o PC dormiu

    FocusSession(const QString &stateFile, std::function<qint64()> clock, QObject *parent = nullptr);

    Phase phase() const { return m_phase; }
    bool active() const { return m_phase != Idle; }
    bool paused() const { return m_paused; }
    bool silencing() const { return m_phase == Work && !m_paused; }
    int cycle() const { return m_cycle; }
    QString preset() const { return m_preset; }
    QString label() const;
    qint64 durationMs() const { return m_durationMs; }
    qint64 remainingMs() const;

    // "25+5": minutos de trabalho e de pausa. false se não entender.
    static bool parsePreset(const QString &spec, int &workSec, int &breakSec);
    void setLongBreakMinutes(int minutes) { m_longBreakMin = minutes; }

    Q_INVOKABLE bool start(const QString &preset);
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void cancel();
    void onTick();   // público para o teste andar o relógio

signals:
    void changed();
    void tick();
    void started();
    void silencingChanged(bool silencing);
    void phaseChanged(const QString &notice);   // uma fase virou sozinha

private:
    void enter(Phase phase);
    void advance();
    void publish();
    void save() const;
    void load();

    QString m_stateFile;
    std::function<qint64()> m_clock;
    Phase m_phase = Idle;
    bool m_paused = false;
    bool m_silencing = false;   // o último valor avisado
    int m_cycle = 1;
    int m_longBreakMin = 15;
    QString m_preset;
    qint64 m_durationMs = 0;
    qint64 m_endMs = 0;
    qint64 m_remainingMs = 0;
    QTimer m_ticker;
};

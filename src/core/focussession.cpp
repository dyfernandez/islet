// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/focussession.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>

FocusSession::FocusSession(const QString &stateFile, std::function<qint64()> clock, QObject *parent)
    : QObject(parent)
    , m_stateFile(stateFile)
    , m_clock(std::move(clock))
{
    m_ticker.setInterval(250);
    connect(&m_ticker, &QTimer::timeout, this, &FocusSession::onTick);
    load();
}

bool FocusSession::parsePreset(const QString &spec, int &workSec, int &breakSec)
{
    static const QRegularExpression pattern(QStringLiteral("^\\s*(\\d{1,3})\\s*\\+\\s*(\\d{1,3})\\s*$"));
    const auto match = pattern.match(spec);
    if (!match.hasMatch() || match.captured(1).toInt() == 0 || match.captured(2).toInt() == 0)
        return false;
    workSec = match.captured(1).toInt() * 60;
    breakSec = match.captured(2).toInt() * 60;
    return true;
}

QString FocusSession::label() const
{
    switch (m_phase) {
    case Work: return QStringLiteral("Foco · ciclo %1 de %2").arg(m_cycle).arg(kCycles);
    case Break: return QStringLiteral("Pausa · ciclo %1 de %2").arg(m_cycle).arg(kCycles);
    case LongBreak: return QStringLiteral("Pausa longa");
    default: return {};
    }
}

qint64 FocusSession::remainingMs() const
{
    if (m_phase == Idle)
        return 0;
    return m_paused ? m_remainingMs : std::max<qint64>(0, m_endMs - m_clock());
}

bool FocusSession::start(const QString &preset)
{
    int work = 0, rest = 0;
    if (!parsePreset(preset, work, rest))
        return false;
    m_preset = preset.simplified().remove(QLatin1Char(' '));
    m_cycle = 1;
    m_paused = false;
    emit started();
    enter(Work);
    return true;
}

void FocusSession::pause()
{
    if (m_phase == Idle || m_paused)
        return;
    m_remainingMs = remainingMs();
    m_paused = true;
    publish();
}

void FocusSession::resume()
{
    if (m_phase == Idle || !m_paused)
        return;
    m_endMs = m_clock() + m_remainingMs;
    m_paused = false;
    publish();
}

void FocusSession::cancel()
{
    if (m_phase != Idle)
        enter(Idle);
}

void FocusSession::onTick()
{
    if (m_phase == Idle || m_paused)
        return;
    const qint64 late = m_clock() - m_endMs;
    if (late < 0)
        emit tick();
    else if (late > kOverdueMs)
        enter(Idle);   // sem aviso nem fila de sons: o ciclo já não vale
    else
        advance();
}

void FocusSession::advance()
{
    QString notice;
    if (m_phase == Work && m_cycle >= kCycles) {
        notice = QStringLiteral("Pausa longa de %1 min").arg(m_longBreakMin);
        enter(LongBreak);
    } else if (m_phase == Work) {
        enter(Break);
        notice = QStringLiteral("Pausa de %1 min").arg(m_durationMs / 60000);
    } else if (m_phase == Break) {
        ++m_cycle;
        enter(Work);
        notice = label();
    } else {
        notice = QStringLiteral("Foco concluído");
        enter(Idle);
    }
    emit phaseChanged(notice);
}

void FocusSession::enter(Phase phase)
{
    m_phase = phase;
    m_paused = false;
    int work = 0, rest = 0;
    parsePreset(m_preset, work, rest);
    const int seconds = phase == Work ? work : phase == Break ? rest : phase == LongBreak ? m_longBreakMin * 60 : 0;
    m_durationMs = seconds * 1000LL;
    m_endMs = m_clock() + m_durationMs;
    publish();
}

void FocusSession::publish()
{
    if (m_phase != Idle && !m_paused)
        m_ticker.start();
    else
        m_ticker.stop();
    save();
    if (m_silencing != silencing()) {
        m_silencing = silencing();
        emit silencingChanged(m_silencing);
    }
    emit changed();
    emit tick();
}

void FocusSession::save() const
{
    if (m_phase == Idle) {
        QFile::remove(m_stateFile);
        return;
    }
    QDir().mkpath(QFileInfo(m_stateFile).absolutePath());
    QSaveFile file(m_stateFile);
    if (!file.open(QIODevice::WriteOnly))
        return;
    const QJsonObject json{{QStringLiteral("phase"), int(m_phase)},
                           {QStringLiteral("paused"), m_paused},
                           {QStringLiteral("cycle"), m_cycle},
                           {QStringLiteral("preset"), m_preset},
                           {QStringLiteral("durationMs"), double(m_durationMs)},
                           {QStringLiteral("endMs"), double(m_endMs)},
                           {QStringLiteral("remainingMs"), double(m_remainingMs)}};
    file.write(QJsonDocument(json).toJson(QJsonDocument::Compact));
    file.commit();
}

void FocusSession::load()
{
    QFile file(m_stateFile);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    m_preset = json.value(QStringLiteral("preset")).toString();
    m_cycle = std::clamp(json.value(QStringLiteral("cycle")).toInt(1), 1, kCycles);
    m_durationMs = qint64(json.value(QStringLiteral("durationMs")).toDouble());
    m_endMs = qint64(json.value(QStringLiteral("endMs")).toDouble());
    m_remainingMs = qint64(json.value(QStringLiteral("remainingMs")).toDouble());
    m_paused = json.value(QStringLiteral("paused")).toBool();
    const int phase = json.value(QStringLiteral("phase")).toInt(Idle);
    int work = 0, rest = 0;
    // Estragado, ou a fase venceu com a ilha fechada: o foco acabou.
    if (phase <= Idle || phase > LongBreak || !parsePreset(m_preset, work, rest)
        || (!m_paused && m_endMs <= m_clock())) {
        file.remove();
        m_paused = false;
        return;
    }
    m_phase = Phase(phase);
    m_silencing = silencing();
    if (!m_paused)
        m_ticker.start();
}

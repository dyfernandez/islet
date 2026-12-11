// SPDX-License-Identifier: GPL-3.0-or-later

#include "features/countdown.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
constexpr int kMaxSeconds = 24 * 3600;
// Um timer que terminou enquanto a ilha estava fechada só volta a aparecer se for recente.
constexpr qint64 kStaleMs = 10 * 60 * 1000;

qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

void playAlarm()
{
    // O som do tema de sons do KDE; se o canberra não existir, o arquivo do freedesktop.
    if (QProcess::startDetached(QStringLiteral("canberra-gtk-play"),
                                {QStringLiteral("-i"), QStringLiteral("alarm-clock-elapsed"),
                                 QStringLiteral("-d"), QStringLiteral("Islet timer")}))
        return;
    QProcess::startDetached(QStringLiteral("paplay"),
                            {QStringLiteral("/usr/share/sounds/freedesktop/stereo/alarm-clock-elapsed.oga")});
}
} // namespace

Countdown::Countdown(QObject *parent)
    : QObject(parent)
{
    m_ticker.setInterval(250);
    connect(&m_ticker, &QTimer::timeout, this, &Countdown::onTick);
    load();
}

int Countdown::parseSeconds(const QString &text)
{
    const QString t = text.trimmed().toLower();
    if (t.isEmpty())
        return -1;

    static const QRegularExpression colon(QStringLiteral("^(\\d{1,3}):(\\d{1,2})$"));
    static const QRegularExpression plain(QStringLiteral("^\\d{1,4}$"));
    static const QRegularExpression hms(QStringLiteral("^(?:(\\d+)\\s*h)?\\s*(?:(\\d+)\\s*m(?:in)?)?\\s*(?:(\\d+)\\s*s)?$"));
    static const QRegularExpression hoursMinutes(QStringLiteral("^(\\d+)\\s*h\\s*(\\d+)$"));

    qint64 seconds = -1;
    if (const auto m = colon.match(t); m.hasMatch()) {
        seconds = m.captured(1).toLongLong() * 60 + m.captured(2).toLongLong();
    } else if (plain.match(t).hasMatch()) {
        seconds = t.toLongLong() * 60;   // número solto = minutos
    } else if (const auto m = hoursMinutes.match(t); m.hasMatch()) {
        seconds = m.captured(1).toLongLong() * 3600 + m.captured(2).toLongLong() * 60;
    } else if (const auto m = hms.match(t); m.hasMatch() && (m.captured(1).size() || m.captured(2).size() || m.captured(3).size())) {
        seconds = m.captured(1).toLongLong() * 3600 + m.captured(2).toLongLong() * 60 + m.captured(3).toLongLong();
    }
    return seconds >= 1 && seconds <= kMaxSeconds ? int(seconds) : -1;
}

QString Countdown::stateFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/timer.json");
}

QString Countdown::endsAtText() const
{
    const qint64 end = m_state == Paused ? nowMs() + m_remainingMs : m_endMs;
    return QDateTime::fromMSecsSinceEpoch(end).toString(QStringLiteral("hh:mm"));
}

qint64 Countdown::remainingMs() const
{
    switch (m_state) {
    case Running: return std::max<qint64>(0, m_endMs - nowMs());
    case Paused: return m_remainingMs;
    default: return 0;
    }
}

void Countdown::setState(State state)
{
    m_state = state;
    if (state == Running)
        m_ticker.start();
    else
        m_ticker.stop();
    save();
    emit changed();
    emit tick();
}

bool Countdown::start(const QString &spec, const QString &label)
{
    const int seconds = parseSeconds(spec);
    if (seconds < 0)
        return false;
    startSeconds(seconds, label);
    return true;
}

void Countdown::startSeconds(int seconds, const QString &label)
{
    if (seconds < 1 || seconds > kMaxSeconds)
        return;
    m_durationMs = qint64(seconds) * 1000;
    m_label = label.trimmed();
    m_endMs = nowMs() + m_durationMs;
    setState(Running);
}

void Countdown::pause()
{
    if (m_state != Running)
        return;
    m_remainingMs = remainingMs();
    setState(Paused);
}

void Countdown::resume()
{
    if (m_state != Paused)
        return;
    m_endMs = nowMs() + m_remainingMs;
    setState(Running);
}

void Countdown::cancel()
{
    if (!active())
        return;
    setState(Idle);
}

void Countdown::dismiss()
{
    if (m_state == Finished)
        setState(Idle);
}

void Countdown::snooze(int seconds)
{
    if (m_state != Finished)
        return;
    startSeconds(seconds, m_label);
}

void Countdown::onTick()
{
    if (m_state != Running)
        return;
    if (m_endMs - nowMs() <= 0)
        finish(true);
    else
        emit tick();
}

void Countdown::finish(bool playSound)
{
    setState(Finished);
    if (playSound) {
        playAlarm();
        emit finishedNow();
    }
}

void Countdown::save() const
{
    if (m_state == Idle) {
        QFile::remove(stateFile());
        return;
    }
    QDir().mkpath(QFileInfo(stateFile()).absolutePath());
    QSaveFile file(stateFile());
    if (!file.open(QIODevice::WriteOnly))
        return;
    const QJsonObject json{{QStringLiteral("state"), int(m_state)},
                           {QStringLiteral("endMs"), QString::number(m_endMs)},
                           {QStringLiteral("remainingMs"), QString::number(m_remainingMs)},
                           {QStringLiteral("durationMs"), QString::number(m_durationMs)},
                           {QStringLiteral("label"), m_label}};
    file.write(QJsonDocument(json).toJson(QJsonDocument::Compact));
    file.commit();
}

void Countdown::load()
{
    QFile file(stateFile());
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    const int state = json.value(QStringLiteral("state")).toInt(Idle);
    m_endMs = json.value(QStringLiteral("endMs")).toString().toLongLong();
    m_remainingMs = json.value(QStringLiteral("remainingMs")).toString().toLongLong();
    m_durationMs = json.value(QStringLiteral("durationMs")).toString().toLongLong();
    m_label = json.value(QStringLiteral("label")).toString();
    if (m_durationMs <= 0)
        return;

    if (state == Paused) {
        m_state = Paused;
    } else if (state == Running) {
        if (m_endMs > nowMs()) {
            m_state = Running;
            m_ticker.start();
        } else if (nowMs() - m_endMs < kStaleMs) {
            m_state = Finished;   // acabou com a ilha fechada, há pouco: mostra, sem som
        } else {
            QFile::remove(stateFile());
        }
    } else if (state == Finished && nowMs() - m_endMs < kStaleMs) {
        m_state = Finished;
    } else {
        QFile::remove(stateFile());
    }
}

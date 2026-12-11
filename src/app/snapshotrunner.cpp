// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/snapshotrunner.h"

#include "features/demo.h"

#include <QImage>
#include <QQuickWindow>
#include <QTimer>

namespace {
// A janela precisa aparecer e carregar as imagens antes do primeiro passo.
constexpr int kFirstDelayMs = 800;
// O quadro sai 2,5 s depois do passo, com a ilha já assentada; passos curtos saem antes.
constexpr int kMaxSettleMs = 2500;
constexpr int kMinSettleMs = 500;
}

SnapshotRunner::SnapshotRunner(QQuickWindow *window, Demo *demo, const QDir &outDir, QObject *parent)
    : QObject(parent)
    , m_window(window)
    , m_demo(demo)
    , m_outDir(outDir)
{
}

void SnapshotRunner::start()
{
    m_outDir.mkpath(QStringLiteral("."));
    QTimer::singleShot(kFirstDelayMs, this, &SnapshotRunner::nextStep);
}

// Segue o ritmo da própria demo (os avisos esperam a vez na fila, então emendar os passos
// mostraria o estado anterior); só o quadro é tirado antes do fim da espera.
void SnapshotRunner::nextStep()
{
    if (!m_demo->advance()) {
        emit finished(m_exitCode);
        return;
    }
    ++m_index;
    // Nome estável: número do passo + nome curto (ex.: 03-call.png).
    const QString name = QStringLiteral("%1-%2").arg(m_index, 2, 10, QLatin1Char('0')).arg(m_demo->lastKey());
    const int afterMs = m_demo->lastAfterMs();
    const int waitMs = m_demo->nextDelayMs();   // até o próximo passo (0 se este é o último)
    const int settleMs = waitMs > 0 ? qBound(kMinSettleMs, waitMs - 400, kMaxSettleMs) : kMaxSettleMs;
    QTimer::singleShot(settleMs, this, [this, name, afterMs, waitMs, settleMs] {
        grab(name);
        if (afterMs > 0) {
            // O timer é de verdade (8 s no relógio): espera ele acabar em vez de adivinhar o tempo.
            grabWhenTimerFinished(name + QStringLiteral("-later"), afterMs);
            return;
        }
        QTimer::singleShot(qMax(0, waitMs - settleMs), this, &SnapshotRunner::nextStep);
    });
}

void SnapshotRunner::grabWhenTimerFinished(const QString &name, int timeoutMs)
{
    auto *poll = new QTimer(this);
    connect(poll, &QTimer::timeout, this, [this, poll, name, timeoutMs, elapsed = 0]() mutable {
        elapsed += 100;
        const bool timedOut = elapsed >= timeoutMs + 3000;
        if (!m_demo->timerFinished() && !timedOut)
            return;
        poll->stop();
        poll->deleteLater();
        if (timedOut)
            qWarning("islet: o timer não terminou a tempo; quadro %s pode estar errado", qPrintable(name));
        QTimer::singleShot(kMaxSettleMs, this, [this, name] {   // deixa o alerta assentar
            grab(name);
            nextStep();
        });
    });
    poll->start(100);
}

void SnapshotRunner::grab(const QString &name)
{
    const QImage image = m_window->grabWindow();
    const QString path = m_outDir.filePath(name + QStringLiteral(".png"));
    if (image.isNull() || !image.save(path)) {
        qWarning("islet: não consegui gravar %s", qPrintable(path));
        m_exitCode = 1;
        return;
    }
    qInfo("islet snapshot: %s", qPrintable(path));
}

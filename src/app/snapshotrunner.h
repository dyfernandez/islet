// SPDX-License-Identifier: GPL-3.0-or-later
//
// O modo `islet --snapshot`: avança a demo um passo por vez e grava um PNG da janela da ilha
// em cada estado, sem esperar os tempos da demo (usado pelo teste visual).
#pragma once

#include <QDir>
#include <QObject>

class Demo;
class QQuickWindow;

class SnapshotRunner : public QObject
{
    Q_OBJECT

public:
    // `window` e `demo` precisam viver mais que este objeto. `outDir` é criada se não existir.
    SnapshotRunner(QQuickWindow *window, Demo *demo, const QDir &outDir, QObject *parent = nullptr);

    // Começa pelo primeiro passo (depois de a janela aparecer).
    void start();

signals:
    // Terminou: 0 se gravou tudo, 1 se algum quadro falhou.
    void finished(int exitCode);

private:
    void nextStep();
    void grab(const QString &name);
    void grabWhenTimerFinished(const QString &name, int timeoutMs);

    QQuickWindow *m_window;
    Demo *m_demo;
    QDir m_outDir;
    int m_index = 0;
    int m_exitCode = 0;
};

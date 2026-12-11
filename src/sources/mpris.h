// SPDX-License-Identifier: GPL-3.0-or-later
//
// Leitura de players de mídia via MPRIS (D-Bus).
// Qualquer player que siga o padrão (Spotify, navegadores, mpv, VLC...) aparece
// no barramento de sessão como "org.mpris.MediaPlayer2.<nome>".

#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Um player de mídia. Guarda o último estado que ele nos contou.
class MprisPlayer : public QObject
{
    Q_OBJECT
public:
    explicit MprisPlayer(const QString &service, QObject *parent = nullptr);

    void refresh();          // pede todas as propriedades (assíncrono)
    void refreshPosition();  // pede só a posição atual (assíncrono)
    void call(const QString &method); // PlayPause, Next, Previous...
    void setVolume(double value);     // 0.0 a 1.0

    QString service;
    QString status;           // "Playing", "Paused" ou "Stopped"
    QString title;
    QString artist;
    QString artUrl;
    qint64 lengthUs = 0;      // microssegundos, como no padrão MPRIS
    qint64 positionUs = 0;
    double volume = -1.0;     // 0.0 a 1.0; negativo = o player não informou
    quint64 playOrder = 0;    // maior = começou a tocar mais recentemente

    bool isPlaying() const { return status == QLatin1String("Playing"); }

    // Vale mostrar este player? Tocando: sim. Pausado: só por alguns minutos
    // depois da última atividade (tocar, pausar ou trocar de faixa). Players que
    // já estavam pausados quando a ilha abriu nunca ganham atividade e ficam de fora.
    bool isEligible(qint64 nowMs) const;
    qint64 lastActiveMs = 0;  // milissegundos desde 1970; 0 = nunca teve atividade

signals:
    void changed();
    void positionUpdated();
    void volumeChanged();

private slots:
    void onPropertiesChanged(const QString &interface, const QVariantMap &changedProps,
                             const QStringList &invalidated);

private:
    void apply(const QVariantMap &props);
    bool m_seen = false;      // já recebemos o primeiro estado do player?
};

// Junta todos os players e expõe ao QML só o "player atual".
class MprisController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Mpris)

    Q_PROPERTY(bool hasPlayer READ hasPlayer NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QString artUrl READ artUrl NOTIFY changed)
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged) // 0.0 a 1.0
    Q_PROPERTY(int positionSeconds READ positionSeconds NOTIFY progressChanged) // 0 se desconhecido
    Q_PROPERTY(int lengthSeconds READ lengthSeconds NOTIFY changed)             // 0 se desconhecido
    Q_PROPERTY(qreal volume READ volume NOTIFY volumeChanged)                   // 0.0 a 1.0; -1 se não há controle

public:
    explicit MprisController(QObject *parent = nullptr);

    bool hasPlayer() const { return m_current != nullptr; }
    bool playing() const { return m_current && m_current->isPlaying(); }
    QString title() const { return m_current ? m_current->title : QString(); }
    QString artist() const { return m_current ? m_current->artist : QString(); }
    QString artUrl() const { return m_current ? m_current->artUrl : QString(); }
    qreal progress() const;
    int positionSeconds() const { return m_current ? int(m_current->positionUs / 1'000'000) : 0; }
    int lengthSeconds() const { return m_current ? int(m_current->lengthUs / 1'000'000) : 0; }
    qreal volume() const { return m_current ? m_current->volume : -1.0; }

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void setVolume(qreal value);

signals:
    void changed();
    void progressChanged();
    void volumeChanged();

private slots:
    void onNameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);

private:
    void useFakePlayer();   // só com ISLET_FAKE_PLAYER (teste visual)
    void scanPlayers();
    void addPlayer(const QString &service);
    void removePlayer(const QString &service);
    // force=true avisa o QML mesmo que o player atual seja o mesmo (os dados dele mudaram).
    void pickCurrent(bool force);

    QHash<QString, MprisPlayer *> m_players;
    MprisPlayer *m_current = nullptr;
    QTimer m_positionTimer;
    QTimer m_scanTimer;
};

// SPDX-License-Identifier: GPL-3.0-or-later

#include "sources/mpris.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDateTime>
#include <QDebug>
#include <QSet>
#include <QFileInfo>
#include <QUrl>
#include <QtMath>

namespace {

const QString kPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kPlayerIface = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kPropsIface = QStringLiteral("org.freedesktop.DBus.Properties");

// Quanto tempo um player pausado continua na tela antes de a pílula sumir.
constexpr qint64 kPausedGraceMs = 2 * 60 * 1000;

// Contador global: cada vez que um player começa a tocar ele ganha o próximo
// número. Assim sabemos qual tocou por último.
quint64 s_playCounter = 0;

// O padrão manda "xesam:artist" como lista de textos, mas alguns players
// mandam um texto só. Aceitamos os dois.
QString joinArtists(const QVariant &v)
{
    if (v.metaType().id() == QMetaType::QString)
        return v.toString();
    return qdbus_cast<QStringList>(v).join(QStringLiteral(", "));
}

} // namespace

// ---------------------------------------------------------------------------
// MprisPlayer
// ---------------------------------------------------------------------------

MprisPlayer::MprisPlayer(const QString &service, QObject *parent)
    : QObject(parent)
    , service(service)
{
    // Sem nome de serviço é o player falso do --snapshot: não há nada no barramento a ouvir.
    if (service.isEmpty())
        return;
    // Pede para ser avisado quando qualquer propriedade do player mudar.
    QDBusConnection::sessionBus().connect(
        service, kPath, kPropsIface, QStringLiteral("PropertiesChanged"), this,
        SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
}

void MprisPlayer::refresh()
{
    auto msg = QDBusMessage::createMethodCall(service, kPath, kPropsIface, QStringLiteral("GetAll"));
    msg << kPlayerIface;

    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QVariantMap> reply = *w;
        if (!reply.isError())
            apply(reply.value());
        w->deleteLater();
    });
}

void MprisPlayer::refreshPosition()
{
    auto msg = QDBusMessage::createMethodCall(service, kPath, kPropsIface, QStringLiteral("Get"));
    msg << kPlayerIface << QStringLiteral("Position");

    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QDBusVariant> reply = *w;
        if (!reply.isError()) {
            positionUs = reply.value().variant().toLongLong();
            emit positionUpdated();
        }
        w->deleteLater();
    });
}

void MprisPlayer::call(const QString &method)
{
    // Dispara e esquece: se o player recusar, não há o que fazer na interface.
    const auto msg = QDBusMessage::createMethodCall(service, kPath, kPlayerIface, method);
    QDBusConnection::sessionBus().asyncCall(msg);
}

bool MprisPlayer::isEligible(qint64 nowMs) const
{
    if (title.isEmpty() || status == QLatin1String("Stopped"))
        return false;
    if (isPlaying())
        return true;
    return nowMs - lastActiveMs < kPausedGraceMs;
}

void MprisPlayer::setVolume(double value)
{
    value = qBound(0.0, value, 1.0);

    // Atualiza já na nossa cópia: assim a barra não "pula de volta" enquanto
    // esperamos o player confirmar. Se ele recusar, o próximo aviso dele corrige.
    if (!qFuzzyCompare(volume + 1.0, value + 1.0)) {
        volume = value;
        emit volumeChanged();
    }

    auto msg = QDBusMessage::createMethodCall(service, kPath, kPropsIface, QStringLiteral("Set"));
    msg << kPlayerIface << QStringLiteral("Volume") << QVariant::fromValue(QDBusVariant(value));
    QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisPlayer::onPropertiesChanged(const QString &interface, const QVariantMap &changedProps,
                                      const QStringList &)
{
    if (interface == kPlayerIface)
        apply(changedProps);
}

// Copia para os campos da classe o que veio do D-Bus e avisa se algo mudou.
void MprisPlayer::apply(const QVariantMap &props)
{
    bool dirty = false;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    // A primeira atualização é só o "estado inicial": não conta como atividade.
    const bool firstUpdate = !m_seen;
    m_seen = true;

    if (props.contains(QStringLiteral("PlaybackStatus"))) {
        const QString s = props.value(QStringLiteral("PlaybackStatus")).toString();
        if (s != status) {
            const bool wasPlaying = isPlaying();
            status = s;
            if (isPlaying()) {
                playOrder = ++s_playCounter;
                lastActiveMs = now;
            } else if (wasPlaying) {
                lastActiveMs = now; // acabou de pausar: começa a contagem para sumir
            }
            dirty = true;
        }
    }

    if (props.contains(QStringLiteral("Metadata"))) {
        const QVariantMap md = qdbus_cast<QVariantMap>(props.value(QStringLiteral("Metadata")));
        QString newTitle = md.value(QStringLiteral("xesam:title")).toString();
        if (newTitle.isEmpty()) {
            // Alguns players (o Elisa com arquivos em SFTP, o mpv...) não mandam
            // título. Usamos o nome do arquivo, sem a extensão, como reserva.
            const QUrl url(md.value(QStringLiteral("xesam:url")).toString());
            newTitle = QFileInfo(url.fileName()).completeBaseName();
        }
        const QString newArtist = joinArtists(md.value(QStringLiteral("xesam:artist")));
        const QString newArt = md.value(QStringLiteral("mpris:artUrl")).toString();
        // O tamanho vem como inteiro com ou sem sinal, dependendo do player;
        // toLongLong() aceita os dois.
        const qint64 newLength = md.value(QStringLiteral("mpris:length")).toLongLong();

        if (newTitle != title || newArtist != artist || newArt != artUrl || newLength != lengthUs) {
            title = newTitle;
            artist = newArtist;
            artUrl = newArt;
            lengthUs = newLength;
            positionUs = 0; // faixa nova: a posição antiga não vale mais
            if (!firstUpdate)
                lastActiveMs = now; // trocar de faixa também é atividade
            dirty = true;
            refreshPosition();
        }
    }

    if (props.contains(QStringLiteral("Volume"))) {
        const double v = props.value(QStringLiteral("Volume")).toDouble();
        if (!qFuzzyCompare(volume + 1.0, v + 1.0)) {
            volume = v;
            emit volumeChanged();
        }
    }

    if (props.contains(QStringLiteral("Position")))
        positionUs = props.value(QStringLiteral("Position")).toLongLong();

    if (dirty)
        emit changed();
}

// ---------------------------------------------------------------------------
// MprisController
// ---------------------------------------------------------------------------

MprisController::MprisController(QObject *parent)
    : QObject(parent)
{
    // `islet --snapshot` (teste visual): uma faixa fixa, para o quadro não depender do que toca
    // na máquina. Não ouve o barramento nem atualiza a posição.
    if (qEnvironmentVariableIsSet("ISLET_FAKE_PLAYER")) {
        useFakePlayer();
        return;
    }

    auto bus = QDBusConnection::sessionBus();

    // Players que abrem ou fecham depois de nós.
    bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), this,
                SLOT(onNameOwnerChanged(QString, QString, QString)));

    // Players que já estavam abertos, e uma conferência periódica: se o sinal
    // NameOwnerChanged falhar ou chegar fora de ordem, a ilha se corrige sozinha.
    scanPlayers();
    m_scanTimer.setInterval(15000);
    connect(&m_scanTimer, &QTimer::timeout, this, &MprisController::scanPlayers);
    m_scanTimer.start();

    // O MPRIS não avisa quando a posição muda, então perguntamos 1x por segundo
    // (só enquanto algo está tocando).
    m_positionTimer.setInterval(1000);
    connect(&m_positionTimer, &QTimer::timeout, this, [this] {
        if (!m_current)
            return;
        if (m_current->isPlaying())
            m_current->refreshPosition();
        else
            pickCurrent(false); // o prazo do player pausado pode ter acabado
    });
    m_positionTimer.start();
}

void MprisController::useFakePlayer()
{
    auto *player = new MprisPlayer(QString(), this);
    player->status = QStringLiteral("Playing");
    player->title = QStringLiteral("Carry You Home");
    player->artist = QStringLiteral("Alex Warren");
    player->lengthUs = 160'000'000;
    player->positionUs = 37'000'000;
    player->volume = 0.7;
    player->playOrder = ++s_playCounter;
    m_players.insert(QStringLiteral("fake"), player);
    m_current = player;
}

qreal MprisController::progress() const
{
    if (!m_current || m_current->lengthUs <= 0)
        return 0.0;
    return qBound<qreal>(0.0, qreal(m_current->positionUs) / qreal(m_current->lengthUs), 1.0);
}

void MprisController::playPause()
{
    if (m_current)
        m_current->call(QStringLiteral("PlayPause"));
}

void MprisController::next()
{
    if (m_current)
        m_current->call(QStringLiteral("Next"));
}

void MprisController::previous()
{
    if (m_current)
        m_current->call(QStringLiteral("Previous"));
}

void MprisController::setVolume(qreal value)
{
    if (m_current)
        m_current->setVolume(value);
}

void MprisController::onNameOwnerChanged(const QString &name, const QString &oldOwner,
                                         const QString &newOwner)
{
    if (!name.startsWith(kPrefix))
        return;
    if (!oldOwner.isEmpty())
        removePlayer(name);
    if (!newOwner.isEmpty())
        addPlayer(name);
}

// Compara os players do barramento com os que conhecemos: inclui os que faltam,
// tira os que sumiram e pede de novo as propriedades dos que ficaram.
void MprisController::scanPlayers()
{
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().interface()->asyncCall(QStringLiteral("ListNames")), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        const QDBusPendingReply<QStringList> reply = *w;
        w->deleteLater();
        if (reply.isError())
            return;
        QSet<QString> present;
        for (const QString &name : reply.value()) {
            if (name.startsWith(kPrefix))
                present.insert(name);
        }
        for (const QString &name : present) {
            if (!m_players.contains(name)) {
                qInfo().noquote() << "mpris: player encontrado na conferência:" << name;
                addPlayer(name);
            } else {
                m_players.value(name)->refresh();
            }
        }
        const QStringList known = m_players.keys();
        for (const QString &name : known) {
            if (!present.contains(name)) {
                qInfo().noquote() << "mpris: player sumiu sem aviso:" << name;
                removePlayer(name);
            }
        }
    });
}

void MprisController::addPlayer(const QString &service)
{
    qInfo().noquote() << "mpris: player entrou:" << service;
    if (m_players.contains(service))
        return;

    auto *player = new MprisPlayer(service, this);
    m_players.insert(service, player);

    connect(player, &MprisPlayer::changed, this, [this] { pickCurrent(true); });
    connect(player, &MprisPlayer::positionUpdated, this, [this, player] {
        if (player == m_current)
            emit progressChanged();
    });
    connect(player, &MprisPlayer::volumeChanged, this, [this, player] {
        if (player == m_current)
            emit volumeChanged();
    });
    player->refresh();
}

void MprisController::removePlayer(const QString &service)
{
    MprisPlayer *player = m_players.take(service);
    if (!player)
        return;
    qInfo().noquote() << "mpris: player saiu:" << service;
    if (player == m_current)
        m_current = nullptr; // não deixar ponteiro para um objeto que vai ser apagado
    player->deleteLater();
    pickCurrent(true);
}

// Escolhe qual player aparece na ilha:
//  1. Quem está tocando. Se houver mais de um, o que começou por último.
//  2. Se ninguém toca, o que já estava na tela (evita trocar de player à toa).
//  3. Se ele saiu de cena, o que teve atividade mais recente (empate: pelo nome,
//     para o resultado ser sempre o mesmo).
// Pausado há mais de 2 minutos não conta: a pílula some até algo voltar a tocar.
void MprisController::pickCurrent(bool force)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    MprisPlayer *best = nullptr;

    for (MprisPlayer *p : std::as_const(m_players)) {
        if (p->isEligible(now) && p->isPlaying() && (!best || p->playOrder > best->playOrder))
            best = p;
    }

    if (!best && m_current && m_current->isEligible(now))
        best = m_current;

    if (!best) {
        for (MprisPlayer *p : std::as_const(m_players)) {
            if (!p->isEligible(now))
                continue;
            if (!best || p->lastActiveMs > best->lastActiveMs
                || (p->lastActiveMs == best->lastActiveMs && p->service < best->service)) {
                best = p;
            }
        }
    }

    if (best == m_current && !force)
        return;

    m_current = best;
    emit changed();
    emit progressChanged();
    emit volumeChanged(); // o player atual pode ter trocado, e cada um tem o seu volume
}

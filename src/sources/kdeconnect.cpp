// SPDX-License-Identifier: GPL-3.0-or-later

#include "sources/kdeconnect.h"

#include "sources/notifications.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QRegularExpression>
#include <QTextDocumentFragment>
#include <QUrl>
#include <QVariantMap>

namespace {

const QString kService = QStringLiteral("org.kde.kdeconnect");
const QString kDaemonPath = QStringLiteral("/modules/kdeconnect");
const QString kDaemonIface = QStringLiteral("org.kde.kdeconnect.daemon");
const QString kPluginIface = QStringLiteral("org.kde.kdeconnect.device.notifications");
const QString kNotifIface = QStringLiteral("org.kde.kdeconnect.device.notifications.notification");

QString pluginPath(const QString &device)
{
    return QStringLiteral("/modules/kdeconnect/devices/%1/notifications").arg(device);
}

QString notifPath(const QString &device, const QString &id)
{
    return pluginPath(device) + QLatin1Char('/') + id;
}

// O KDE Connect põe a contagem no título ("Grupo (9 messages)"); a ilha não precisa dela.
QString cleanTitle(const QString &title)
{
    static const QRegularExpression count(QStringLiteral(R"(\s*\(\d+(\s[^)]*)?\)\s*$)"));
    return QString(title).remove(count).trimmed();
}

QString plainHtml(const QString &html)
{
    QString result = QTextDocumentFragment::fromHtml(html).toPlainText();
    result.remove(QChar(0x200E)).remove(QChar(0x200F));
    return result.simplified();   // junta quebras de linha e espaços repetidos
}

// O texto de uma conversa traz várias mensagens ("<b>Nome</b>\nmsg<br/>msg2<br/>..."). Fica
// só a última; em grupo, com o nome de quem mandou ("Nome: msg").
QString lastMessage(const QString &text, bool group)
{
    static const QRegularExpression lineBreak(QStringLiteral(R"(<br\s*/?>|\n)"),
                                              QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression bold(QStringLiteral(R"(<b>(.*?)</b>)"),
                                         QRegularExpression::CaseInsensitiveOption
                                             | QRegularExpression::DotMatchesEverythingOption);
    QString sender;
    QString last;
    QString lastSender;
    for (QString line : text.split(lineBreak)) {
        const QRegularExpressionMatch m = bold.match(line);
        if (m.hasMatch()) {
            sender = plainHtml(m.captured(1));
            line.remove(m.capturedStart(), m.capturedLength());
        }
        const QString body = plainHtml(line);
        if (!body.isEmpty()) {
            last = body;
            lastSender = sender;
        }
    }
    if (last.isEmpty())
        return plainHtml(text);   // formato inesperado: melhor mostrar tudo do que nada
    return group && !lastSender.isEmpty() ? lastSender + QStringLiteral(": ") + last : last;
}

} // namespace

KdeConnectDeviceWatcher::KdeConnectDeviceWatcher(KdeConnectBridge *bridge, const QString &device)
    : QObject(bridge)
    , m_bridge(bridge)
    , m_device(device)
{
    auto bus = QDBusConnection::sessionBus();
    const QString path = pluginPath(device);
    bus.connect(kService, path, kPluginIface, QStringLiteral("notificationPosted"), this,
                SLOT(notificationPosted(QString)));
    bus.connect(kService, path, kPluginIface, QStringLiteral("notificationUpdated"), this,
                SLOT(notificationUpdated(QString)));
    bus.connect(kService, path, kPluginIface, QStringLiteral("notificationRemoved"), this,
                SLOT(notificationRemoved(QString)));
    bus.connect(kService, QStringLiteral("/modules/kdeconnect/devices/%1/telephony").arg(device),
                QStringLiteral("org.kde.kdeconnect.device.telephony"), QStringLiteral("callReceived"), this,
                SLOT(callReceived(QString, QString, QString)));
    bus.connect(kService, QStringLiteral("/modules/kdeconnect/devices/%1/battery").arg(device),
                QStringLiteral("org.kde.kdeconnect.device.battery"), QStringLiteral("refreshed"), this,
                SLOT(batteryRefreshed(bool, int)));
}

void KdeConnectDeviceWatcher::notificationPosted(const QString &id) { m_bridge->load(m_device, id); }
void KdeConnectDeviceWatcher::notificationUpdated(const QString &id) { m_bridge->load(m_device, id); }
void KdeConnectDeviceWatcher::notificationRemoved(const QString &id) { emit m_bridge->removed(m_device, id); }
void KdeConnectDeviceWatcher::batteryRefreshed(bool charging, int charge)
{
    emit m_bridge->battery(m_device, charge, charging);
}
void KdeConnectDeviceWatcher::callReceived(const QString &event, const QString &number, const QString &name)
{
    emit m_bridge->call(m_device, event, number, name);
}

KdeConnectBridge::KdeConnectBridge(QObject *parent)
    : QObject(parent)
{
    // Aparelhos que entram ou saem da lista (pareamento novo, por exemplo).
    QDBusConnection::sessionBus().connect(kService, kDaemonPath, kDaemonIface,
                                          QStringLiteral("deviceListChanged"), this,
                                          SLOT(refreshDevices()));
    refreshDevices();
}

// Escuta todos os aparelhos pareados, conectados ou não: a regra de sinal vale
// mesmo antes de o aparelho aparecer.
void KdeConnectBridge::refreshDevices()
{
    QDBusMessage call = QDBusMessage::createMethodCall(kService, kDaemonPath, kDaemonIface,
                                                       QStringLiteral("devices"));
    call << false << true;   // onlyReachable=false, onlyPaired=true
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QStringList> reply = *w;
        if (reply.isError())
            return;   // KDE Connect não está rodando: sem celular, a ilha segue normal
        for (const QString &device : reply.value())
            watch(device);
    });
}

void KdeConnectBridge::watch(const QString &device)
{
    if (m_watched.contains(device))
        return;
    m_watched.insert(device);
    new KdeConnectDeviceWatcher(this, device);

    // Bateria atual (o sinal só vem quando ela muda).
    QDBusMessage batteryCall = QDBusMessage::createMethodCall(
        kService, QStringLiteral("/modules/kdeconnect/devices/%1/battery").arg(device),
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
    batteryCall << QStringLiteral("org.kde.kdeconnect.device.battery");
    auto *batteryWatcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(batteryCall), this);
    connect(batteryWatcher, &QDBusPendingCallWatcher::finished, this,
            [this, device](QDBusPendingCallWatcher *w) {
                w->deleteLater();
                const QDBusPendingReply<QVariantMap> reply = *w;
                if (reply.isError())
                    return;   // aparelho desconectado: o sinal avisa quando voltar
                const QVariantMap p = reply.value();
                if (p.value(QStringLiteral("hasBattery"), true).toBool())
                    emit battery(device, p.value(QStringLiteral("charge")).toInt(),
                                 p.value(QStringLiteral("isCharging")).toBool());
            });

    // Notificações que já estavam na tela do celular quando o Islet subiu.
    QDBusMessage call = QDBusMessage::createMethodCall(kService, pluginPath(device), kPluginIface,
                                                       QStringLiteral("activeNotifications"));
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, device](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusPendingReply<QStringList> reply = *w;
        if (reply.isError())
            return;
        // Só as 3 mais recentes: abrir a ilha com tudo que está pendente seria barulho.
        const QStringList ids = reply.value();
        for (qsizetype i = qMax<qsizetype>(0, ids.size() - 3); i < ids.size(); ++i)
            load(device, ids.at(i), true);
    });
}

void KdeConnectBridge::load(const QString &device, const QString &id, bool initial)
{
    QDBusMessage call = QDBusMessage::createMethodCall(kService, notifPath(device, id),
                                                       QStringLiteral("org.freedesktop.DBus.Properties"),
                                                       QStringLiteral("GetAll"));
    call << kNotifIface;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, device, id, initial](QDBusPendingCallWatcher *w) {
                w->deleteLater();
                const QDBusPendingReply<QVariantMap> reply = *w;
                if (reply.isError())
                    return;   // a notificação sumiu entre o aviso e a leitura
                const QVariantMap p = reply.value();

                const QString app = p.value(QStringLiteral("appName")).toString();
                const QString title = cleanTitle(p.value(QStringLiteral("title")).toString());
                const bool isConversation = p.value(QStringLiteral("isConversation")).toBool();
                const QString rawText = p.value(QStringLiteral("text")).toString();
                const QString text = isConversation
                    ? lastMessage(rawText, p.value(QStringLiteral("isGroupConversation")).toBool())
                    : plainHtml(rawText);
                const bool canReply = !p.value(QStringLiteral("replyId")).toString().isEmpty();

                // Silenciosas (prioridade baixa no Android) e vazias ficam de fora.
                if (p.value(QStringLiteral("silent")).toBool() || (title.isEmpty() && text.isEmpty()))
                    return;
                // O app de telefone do Android avisa de cada chamada; a ilha já mostra as
                // chamadas pelo plugin de telefonia (cartão e "chamada perdida"), sem repetir.
                // O internalId tem a forma "usuário|pacote|id|tag|uid".
                const QString package = p.value(QStringLiteral("internalId")).toString()
                                            .section(QLatin1Char('|'), 1, 1);
                static const QRegularExpression dialer(QStringLiteral(R"(\.(dialer|incallui|telecom)\b|^com\.android\.phone$)"));
                if (!canReply && dialer.match(package).hasMatch())
                    return;

                // O "resumo" do app (título igual ao nome do app, sem resposta) só repete
                // as conversas, tipo "12 mensagens de 2 conversas".
                if (!canReply && title == app)
                    return;

                QString icon;
                if (p.value(QStringLiteral("hasIcon")).toBool()) {
                    const QString path = p.value(QStringLiteral("iconPath")).toString();
                    if (!path.isEmpty())
                        icon = QUrl::fromLocalFile(path).toString();
                }
                emit posted(device, id, app, icon, title, text, canReply, initial || islet::doNotDisturb());
            });
}

void KdeConnectBridge::sendReply(const QString &device, const QString &id, const QString &message)
{
    if (message.trimmed().isEmpty())
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(kService, notifPath(device, id), kNotifIface,
                                                       QStringLiteral("sendReply"));
    call << message;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError())
            qWarning("islet: não consegui mandar a resposta: %s", qPrintable(w->error().message()));
    });
}

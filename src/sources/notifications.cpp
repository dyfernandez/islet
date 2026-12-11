// SPDX-License-Identifier: GPL-3.0-or-later

#include "sources/notifications.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextDocumentFragment>
#include <QUrl>

namespace {

// Urgência segundo a especificação: 0 baixa, 1 normal, 2 crítica.
constexpr int kLowUrgency = 0;
constexpr int kCriticalUrgency = 2;

// Texto de notificação pode trazer um HTML simples (<b>, <i>, <a>). A ilha mostra
// texto puro, então tiramos as marcas.
QString plain(const QString &text)
{
    QString result = QTextDocumentFragment::fromHtml(text).toPlainText();
    // Marcas invisíveis de direção do texto (o WhatsApp web manda várias).
    result.remove(QChar(0x200E)).remove(QChar(0x200F));
    return result.trimmed();
}

// Nome de ícone, caminho de arquivo ou nada -> valor para Image.source.
QString iconSource(const QString &icon)
{
    if (icon.isEmpty())
        return {};
    if (icon.startsWith(QLatin1Char('/')))
        return QUrl::fromLocalFile(icon).toString();
    if (icon.startsWith(QLatin1String("file://")))
        return icon;
    return QStringLiteral("image://icon/") + icon;
}

} // namespace

bool islet::doNotDisturb()
{
    QDBusInterface iface(QStringLiteral("org.freedesktop.Notifications"),
                         QStringLiteral("/org/freedesktop/Notifications"),
                         QStringLiteral("org.freedesktop.Notifications"), QDBusConnection::sessionBus());
    return iface.isValid() && iface.property("Inhibited").toBool();
}

NotificationMonitor::NotificationMonitor(QObject *parent)
    : QObject(parent)
{
    m_restartTimer.setSingleShot(true);
    m_restartTimer.setInterval(3000);
    connect(&m_restartTimer, &QTimer::timeout, this, &NotificationMonitor::start);

    connect(&m_process, &QProcess::readyReadStandardOutput, this, &NotificationMonitor::onReadyRead);
    // Se o busctl cair, tenta de novo em 3 s (sem isso, ficaríamos mudos para sempre).
    connect(&m_process, &QProcess::finished, this, [this] {
        if (!m_quitting)
            m_restartTimer.start();
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            qWarning("islet: busctl não encontrado; notificações do desktop desligadas");
            return;   // sem programa não adianta insistir
        }
    });

    start();
}

NotificationMonitor::~NotificationMonitor()
{
    m_quitting = true;
    m_process.terminate();
    m_process.waitForFinished(500);
}

void NotificationMonitor::start()
{
    m_buffer.clear();
    m_process.start(QStringLiteral("busctl"),
                    {QStringLiteral("--user"),
                     QStringLiteral("monitor"),
                     QStringLiteral("--json=short"),
                     QStringLiteral("--match"),
                     QStringLiteral("type='method_call',interface='org.freedesktop.Notifications',"
                                    "member='Notify'"),
                     // para saber quando o aviso de chamada do KDE Connect é fechado:
                     QStringLiteral("--match"),
                     QStringLiteral("type='method_call',interface='org.freedesktop.Notifications',"
                                    "member='CloseNotification'"),
                     QStringLiteral("--match"),
                     QStringLiteral("type='method_return'")});
}

void NotificationMonitor::onReadyRead()
{
    m_buffer += m_process.readAllStandardOutput();
    // Uma chamada por linha; a última pode vir pela metade, então fica no buffer.
    qsizetype newline;
    while ((newline = m_buffer.indexOf('\n')) >= 0) {
        handleLine(m_buffer.left(newline));
        m_buffer.remove(0, newline + 1);
    }
    // Proteção: uma linha gigante sem fim não pode crescer sem limite.
    if (m_buffer.size() > 1'000'000)
        m_buffer.clear();
}

void NotificationMonitor::handleLine(const QByteArray &line)
{
    const QJsonObject message = QJsonDocument::fromJson(line).object();
    const QString type = message.value(QLatin1String("type")).toString();
    const QString member = message.value(QLatin1String("member")).toString();

    // A resposta do Notify de chamada traz o id do aviso.
    if (type == QLatin1String("method_return")) {
        if (m_pendingCallKey.isEmpty())
            return;
        const QString key = message.value(QLatin1String("destination")).toString() + QLatin1Char('|')
            + QString::number(message.value(QLatin1String("reply_cookie")).toInteger(-1));
        if (key == m_pendingCallKey) {
            m_callNotificationId = message.value(QLatin1String("payload")).toObject()
                                       .value(QLatin1String("data")).toArray().at(0).toInteger(-1);
            m_pendingCallKey.clear();
        }
        return;
    }
    if (member == QLatin1String("CloseNotification")) {
        const qint64 id = message.value(QLatin1String("payload")).toObject()
                              .value(QLatin1String("data")).toArray().at(0).toInteger(-2);
        if (m_callNotificationId >= 0 && id == m_callNotificationId) {
            m_callNotificationId = -1;
            emit callStopped();
        }
        return;
    }
    // Daqui para baixo só interessam as chamadas Notify; o monitor também avisa de si mesmo.
    if (member != QLatin1String("Notify"))
        return;

    // Argumentos: app_name, replaces_id, app_icon, summary, body, actions, hints, timeout.
    const QJsonArray args = message.value(QLatin1String("payload")).toObject()
                                .value(QLatin1String("data")).toArray();
    if (args.size() < 7)
        return;

    QString app = args[0].toString();
    const QString title = plain(args[3].toString());
    const QString body = plain(args[4].toString());
    const QJsonObject hints = args[6].toObject();

    if (title.isEmpty() && body.isEmpty())
        return;
    // As do celular e as de chamada que o KDE Connect cria chegam por um caminho melhor
    // (direto do daemon dele): aqui seriam duplicadas.
    const QString eventId = hints.value(QLatin1String("x-kde-eventId")).toObject()
                                .value(QLatin1String("data")).toString();
    const bool fromKdeConnect = hints.value(QLatin1String("desktop-entry")).toObject()
                                    .value(QLatin1String("data")).toString()
        == QLatin1String("org.kde.kdeconnect.daemon");
    // Guarda a chave do aviso de chamada pra achar o id dele na resposta.
    if (fromKdeConnect && eventId == QLatin1String("callReceived")) {
        m_pendingCallKey = message.value(QLatin1String("sender")).toString() + QLatin1Char('|')
            + QString::number(message.value(QLatin1String("cookie")).toInteger(-1));
        m_callNotificationId = -1;
    }
    if (fromKdeConnect
        && (eventId == QLatin1String("notification") || eventId == QLatin1String("callReceived")
            || eventId == QLatin1String("missedCall") || eventId == QLatin1String("talking")))
        return;

    // Navegadores informam o site de origem; é mais útil que o nome do navegador.
    const QString origin = hints.value(QLatin1String("x-kde-origin-name")).toObject()
                               .value(QLatin1String("data")).toString();
    if (!origin.isEmpty())
        app = origin;

    // As nossas (e as de urgência baixa) ficam de fora.
    if (app.compare(QLatin1String("islet"), Qt::CaseInsensitive) == 0)
        return;
    const int urgency = hints.value(QLatin1String("urgency")).toObject()
                            .value(QLatin1String("data")).toInt(1);
    if (urgency == kLowUrgency)
        return;

    // Ícone: o campo app_icon; senão a dica image-path; senão o desktop-entry.
    QString icon = args[2].toString();
    if (icon.isEmpty())
        icon = hints.value(QLatin1String("image-path")).toObject().value(QLatin1String("data")).toString();
    if (icon.isEmpty())
        icon = hints.value(QLatin1String("desktop-entry")).toObject().value(QLatin1String("data")).toString();

    emit received(app, iconSource(icon), title, body, islet::doNotDisturb(), urgency == kCriticalUrgency);
}

IconProvider::IconProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const int edge = requestedSize.isValid() && requestedSize.width() > 0 ? requestedSize.width() : 64;
    const QIcon icon = QIcon::fromTheme(id);
    if (icon.isNull())
        return {};   // o QML mostra o ícone de reserva
    const QImage image = icon.pixmap(edge, edge).toImage();
    if (size)
        *size = image.size();
    return image;
}

// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/ipcservice.h"

#include "features/countdown.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>

namespace {
const QString kService = QStringLiteral("org.islet.Islet");
const QString kPath = QStringLiteral("/Islet");
}

IpcService::IpcService(Countdown *countdown, QObject *parent)
    : QObject(parent)
    , m_countdown(countdown)
{
}

bool IpcService::startTimer(const QString &spec, const QString &label)
{
    return m_countdown->start(spec, label);
}

void IpcService::toggleHome()
{
    emit homeToggleRequested();
}

void IpcService::open()
{
    emit settingsRequested();
}

void IpcService::testNotification()
{
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    call << QStringLiteral("Islet teste") << uint(0) << QString() << QStringLiteral("Notificação de teste")
         << QStringLiteral("A ilha está funcionando.") << QStringList() << QVariantMap() << 5000;
    QDBusConnection::sessionBus().asyncCall(call);
}

bool IpcService::claimName()
{
    return QDBusConnection::sessionBus().registerService(kService);
}

void IpcService::publish()
{
    QDBusConnection::sessionBus().registerObject(kPath, this, QDBusConnection::ExportAllInvokables);
}

bool IpcService::askRunning(const QString &method, const QVariantList &arguments)
{
    QDBusInterface running(kService, kPath, kService, QDBusConnection::sessionBus());
    if (!running.isValid())
        return false;
    running.callWithArgumentList(QDBus::Block, method, arguments);
    return true;
}

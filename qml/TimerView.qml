// SPDX-License-Identifier: GPL-3.0-or-later
//
// O timer ou o foco em andamento quando estão sozinhos na ilha (sem música): ícone e tempo que
// falta. Só desenha; a contagem chega pronta (Countdown ou FocusSession).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var timer              // o Countdown ou o FocusSession
    property color tone: Theme.orange
    property bool focusing: false

    visible: opacity > 0
    Reveal { target: view; shown: view.shown }
    Row {
        anchors.centerIn: parent
        spacing: 7
        Icon {
            name: view.focusing ? "target" : "timer"
            size: 16
            color: view.timer.paused ? Theme.textSecondary : view.tone
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: TimeFormat.remaining(view.timer.remainingMs)
            color: view.timer.paused ? Theme.textSecondary : view.tone
            font.pixelSize: Theme.fontSecondary
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}

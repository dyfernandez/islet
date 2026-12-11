// SPDX-License-Identifier: GPL-3.0-or-later
//
// O timer em andamento quando está sozinho na ilha (sem música): ícone e tempo que falta.
// Só desenha; a contagem é do Countdown (src/features/countdown.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var timer              // o Countdown

    visible: opacity > 0
    Reveal { target: view; shown: view.shown }
    Row {
        anchors.centerIn: parent
        spacing: 7
        Icon {
            name: "timer"
            size: 16
            color: view.timer.paused ? Theme.textSecondary : Theme.orange
            anchors.verticalCenter: parent.verticalCenter
        }
        Text {
            text: TimeFormat.remaining(view.timer.remainingMs)
            color: view.timer.paused ? Theme.textSecondary : Theme.orange
            font.pixelSize: Theme.fontSecondary
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}

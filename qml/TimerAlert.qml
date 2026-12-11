// SPDX-License-Identifier: GPL-3.0-or-later
//
// O cartão de "Acabou": o timer terminou, com os botões +5 min e Parar.
// Só desenha; a contagem é do Countdown (src/features/countdown.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var timer              // o Countdown

    visible: opacity > 0
    Reveal { target: view; shown: view.shown }

    // Ícone do timer laranja num círculo de 48 (o anel laranja em volta é do Main).
    Rectangle {
        id: alertIcon
        width: 48
        height: 48
        radius: 24
        color: Theme.surfaceInner2
        x: 14
        anchors.verticalCenter: parent.verticalCenter
        Icon {
            anchors.centerIn: parent
            name: "timer"
            animation: view.shown ? "shake" : "none"
            size: 24
            color: Theme.orange
        }
    }
    Column {
        anchors.left: alertIcon.right
        anchors.leftMargin: 12
        anchors.right: alertButtons.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        Text {
            text: "Acabou"
            color: Theme.text
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: view.timer.label !== "" ? view.timer.label : "Timer de " + TimeFormat.duration(view.timer.durationMs)
            color: Theme.textSecondary
            font.pixelSize: Theme.fontSecondary
            elide: Text.ElideRight
        }
    }
    Row {
        id: alertButtons
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        Rectangle {
            width: snoozeLabel.implicitWidth + 24
            height: 32
            radius: 16
            color: snoozeArea.pressed ? Theme.trackColor : Theme.surfaceInner2
            Text { id: snoozeLabel; anchors.centerIn: parent; text: "+5 min"; color: Theme.text; font.pixelSize: Theme.fontSecondary; font.weight: Font.DemiBold }
            MouseArea { id: snoozeArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.timer.snooze(300) }
        }
        Rectangle {
            width: stopLabel.implicitWidth + 24
            height: 32
            radius: 16
            color: stopArea.pressed ? "#CCFF9F0A" : Theme.orange
            Text { id: stopLabel; anchors.centerIn: parent; text: "Parar"; color: "black"; font.pixelSize: Theme.fontSecondary; font.weight: Font.DemiBold }
            MouseArea { id: stopArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.timer.dismiss() }
        }
    }
}

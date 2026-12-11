// SPDX-License-Identifier: GPL-3.0-or-later
//
// O cartão de "Acabou": o timer terminou, com os botões +5 min e Parar.
// Só desenha; a contagem é do Countdown (src/features/countdown.h).
import QtQuick

Item {
    id: view

    property bool shown: false
    required property var timer              // o Countdown

    opacity: view.shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: motion.duration(Theme.fadeMs); easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easeOut } }

    Icon {
        id: alertIcon
        name: "timer"
        animation: view.shown ? "shake" : "none"
        size: 28
        color: Theme.orange
        x: 22
        anchors.verticalCenter: parent.verticalCenter
    }
    Column {
        anchors.left: alertIcon.right
        anchors.leftMargin: 14
        anchors.right: alertButtons.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        Text {
            text: "Acabou"
            color: Theme.text
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }
        Text {
            width: parent.width
            text: view.timer.label !== "" ? view.timer.label : "Timer de " + TimeFormat.duration(view.timer.durationMs)
            color: Theme.textSecondary
            font.pixelSize: 12
            elide: Text.ElideRight
        }
    }
    Row {
        id: alertButtons
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        Rectangle {
            width: snoozeLabel.implicitWidth + 24
            height: 34
            radius: 17
            color: snoozeArea.pressed ? "#40EBEBF5" : Theme.fill
            Text { id: snoozeLabel; anchors.centerIn: parent; text: "+5 min"; color: Theme.text; font.pixelSize: 13; font.weight: Font.DemiBold }
            MouseArea { id: snoozeArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.timer.snooze(300) }
        }
        Rectangle {
            width: stopLabel.implicitWidth + 24
            height: 34
            radius: 17
            color: stopArea.pressed ? "#CCFF9F0A" : Theme.orange
            Text { id: stopLabel; anchors.centerIn: parent; text: "Parar"; color: "black"; font.pixelSize: 13; font.weight: Font.DemiBold }
            MouseArea { id: stopArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.timer.dismiss() }
        }
    }
}

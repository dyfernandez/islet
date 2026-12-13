// SPDX-License-Identifier: GPL-3.0-or-later
//
// A linha de contagem do Início, igual para o timer (laranja) e o foco (azul): tempo, barra,
// pausar e cancelar. Só desenha.
import QtQuick

Rectangle {
    id: view

    readonly property bool isFocus: focusSession.active
    readonly property var source: isFocus ? focusSession : countdown
    readonly property color tone: source.paused ? Theme.textSecondary : isFocus ? Theme.blue : Theme.orange

    radius: Theme.radiusInner
    color: Theme.surfaceInner

    Icon {
        id: kind
        x: 12
        anchors.verticalCenter: parent.verticalCenter
        name: view.isFocus ? "target" : "timer"
        size: 16
        color: view.tone
    }
    Column {
        id: texts
        anchors.left: kind.right
        anchors.leftMargin: Theme.space3
        anchors.verticalCenter: parent.verticalCenter
        width: 112
        Text {
            text: TimeFormat.remaining(view.source.remainingMs)
            color: view.tone
            font.pixelSize: Theme.fontTitle
            font.weight: Font.DemiBold
            font.features: { "tnum": 1 }
        }
        Text {
            width: parent.width
            text: view.source.paused ? "pausado" : view.source.label !== "" ? view.source.label : "Timer"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
            elide: Text.ElideRight
        }
    }
    Rectangle {
        anchors.left: texts.right
        anchors.leftMargin: Theme.space2
        anchors.right: buttons.left
        anchors.rightMargin: Theme.space3
        anchors.verticalCenter: parent.verticalCenter
        height: 4
        radius: 2
        color: Theme.trackColor
        Rectangle {
            width: parent.width * (view.source.durationMs > 0 ? view.source.remainingMs / view.source.durationMs : 0)
            height: parent.height
            radius: 2
            color: view.tone
        }
    }
    Row {
        id: buttons
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.space2
        // Não Perturbe ligado pelo foco.
        Icon {
            visible: view.isFocus && focusSession.silencing
            anchors.verticalCenter: parent.verticalCenter
            name: "bell-off"
            size: 14
            color: Theme.textSecondary
        }
        Rectangle {
            width: 32; height: 32; radius: 16
            color: pauseArea.pressed ? Theme.trackColor : Theme.surfaceInner2
            Icon { anchors.centerIn: parent; name: view.source.paused ? "play" : "pause"; filled: true; size: 14 }
            MouseArea { id: pauseArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.source.paused ? view.source.resume() : view.source.pause() }
        }
        Rectangle {
            width: 32; height: 32; radius: 16
            color: cancelArea.pressed ? Theme.trackColor : Theme.surfaceInner2
            Icon { anchors.centerIn: parent; name: "close"; size: 14 }
            MouseArea { id: cancelArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.source.cancel() }
        }
    }
}

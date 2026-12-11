// SPDX-License-Identifier: GPL-3.0-or-later
//
// Botão de ação do painel (altura 40, raio 12, fundo cinza do cartão).
import QtQuick

Rectangle {
    id: btn

    property string label
    signal clicked

    implicitWidth: btnText.implicitWidth + 32
    implicitHeight: 40
    radius: 12
    color: btnArea.pressed ? Theme.trackColor : btnArea.containsMouse ? "#3A3A3C" : Theme.surfaceInner2
    Text {
        id: btnText
        anchors.centerIn: parent
        text: btn.label
        color: Theme.text
        font.pixelSize: Theme.fontSecondary
        font.weight: Font.DemiBold
    }
    MouseArea {
        id: btnArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: btn.clicked()
    }
}

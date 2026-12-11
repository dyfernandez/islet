// SPDX-License-Identifier: GPL-3.0-or-later
//
// Um grupo do painel: título em caixa alta e, embaixo, o cartão (fundo cinza, raio 12) com as
// linhas. Linhas filhas entram direto no cartão; o divisor entre elas é de cada linha.
import QtQuick
import QtQuick.Layouts

ColumnLayout {
    id: group

    property string title
    default property alias rows: card.data

    Layout.fillWidth: true
    spacing: Theme.space2

    Text {
        Layout.leftMargin: Theme.space1
        text: group.title.toUpperCase()
        color: Theme.textSecondary
        font.pixelSize: 12
        font.weight: Font.DemiBold
        font.letterSpacing: 0.4
    }
    Rectangle {
        Layout.fillWidth: true
        implicitHeight: card.implicitHeight
        radius: 12
        color: Theme.surfaceInner2
        clip: true
        ColumnLayout {
            id: card
            width: parent.width
            spacing: 0
        }
    }
}

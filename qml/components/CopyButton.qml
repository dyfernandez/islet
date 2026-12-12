// SPDX-License-Identifier: GPL-3.0-or-later
//
// "Copiar 482913": copia o código de verificação do aviso e mostra "Copiado" por um instante.
// Só escreve na área de transferência quando clicado (ver src/ui/clipboardwriter.h).
import QtQuick

ActionPill {
    id: button

    required property string code
    property bool copied: false

    onCodeChanged: copied = false
    onClicked: {
        Clipboard.copy(code)
        copied = true
        reset.restart()
    }

    Icon {
        anchors.verticalCenter: parent.verticalCenter
        name: button.copied ? "check" : "copy"
        size: 14
        color: button.contentColor
    }
    Text {
        visible: !button.compact
        anchors.verticalCenter: parent.verticalCenter
        text: button.copied ? "Copiado" : "Copiar " + button.code
        color: "white"
        font.pixelSize: Theme.fontSecondary
        font.weight: Font.DemiBold
        font.features: { "tnum": 1 }
    }
    Timer {
        id: reset
        interval: 1500
        onTriggered: button.copied = false
    }
}

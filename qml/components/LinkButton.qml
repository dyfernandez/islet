// SPDX-License-Identifier: GPL-3.0-or-later
//
// "Abrir <domínio>": abre o link do aviso no navegador padrão, só com o clique. O domínio de
// verdade fica à vista (em punycode se for sósia) para o usuário ver para onde vai.
import QtQuick

ActionPill {
    id: button

    required property string link
    property bool active: true                // deixa o domínio rolar (só com o cartão na tela)

    onClicked: LinkOpener.open(link)

    Icon {
        anchors.verticalCenter: parent.verticalCenter
        name: "external-link"
        size: 14
        color: button.contentColor
    }
    // "Abrir" fica parado; só o domínio rola quando não cabe (como o título da música).
    Text {
        visible: !button.compact
        anchors.verticalCenter: parent.verticalCenter
        text: "Abrir"
        color: "white"
        font.pixelSize: Theme.fontSecondary
        font.weight: Font.DemiBold
    }
    MarqueeText {
        visible: !button.compact
        anchors.verticalCenter: parent.verticalCenter
        width: Math.min(textWidth, 96)
        text: LinkExtractor.host(button.link)
        color: Qt.rgba(1, 1, 1, 0.8)
        pixelSize: Theme.fontSecondary
        bold: true
        // Parado quando o movimento está desligado ou reduzido (e nos quadros de teste).
        active: button.active && motion.scale > 0 && !motion.reduce
    }
}

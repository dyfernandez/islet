// SPDX-License-Identifier: GPL-3.0-or-later
//
// Painel de configurações do Islet: uma janela normal (a ilha em si nunca recebe
// teclado). Cada assunto é uma seção; para uma opção nova, é só somar uma seção.

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window

Window {
    id: win

    title: "Islet — Configurações"
    width: 520
    height: 600
    minimumWidth: 420
    minimumHeight: 360
    color: "#141416"
    visible: false

    Shortcut {
        sequence: "Esc"
        onActivated: win.close()
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 24

            Item { Layout.preferredHeight: 4 }   // respiro no topo

            // ---- Seção: filtros de notificação ---------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                spacing: 18

                Text {
                    text: "Filtros de notificação"
                    color: "white"
                    font.pixelSize: 18
                    font.bold: true
                }

                ListEditor {
                    Layout.fillWidth: true
                    title: "Apps ignorados"
                    hint: "Notificações desses apps não abrem a ilha nem entram no histórico. "
                          + "Use o nome do app como aparece na ilha."
                    placeholder: "Ex.: Home Assistant"
                    items: config.ignoredApps
                    onEdited: list => config.ignoredApps = list
                }

                ListEditor {
                    Layout.fillWidth: true
                    title: "Títulos ignorados"
                    hint: "Ignora qualquer notificação cujo título contenha o trecho."
                    placeholder: "Ex.: Updating sensors"
                    items: config.ignoredTitles
                    onEdited: list => config.ignoredTitles = list
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                text: "As mudanças valem na hora. Arquivo: " + config.filePath
                color: Qt.alpha("white", 0.4)
                font.pixelSize: 11
                wrapMode: Text.WrapAnywhere
            }

            Item { Layout.preferredHeight: 12 }
        }
    }
}

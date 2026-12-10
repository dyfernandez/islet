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
    height: 680
    minimumWidth: 420
    minimumHeight: 360
    color: Theme.windowBackground
    visible: false

    Shortcut {
        sequence: "Esc"
        onActivated: win.close()
    }

    // Uma opção entre várias (só uma vale), com título e explicação.
    component Choice: Rectangle {
        id: choice
        property string value
        property string label
        property string hint
        readonly property bool selected: config.homeTrigger === value

        Layout.fillWidth: true
        implicitHeight: 54
        radius: 12
        color: Theme.fill
        border.width: selected ? 1 : 0
        border.color: Theme.blue

        Rectangle {
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            radius: 9
            color: "transparent"
            border.width: 2
            border.color: choice.selected ? Theme.blue : Theme.textSecondary
            Rectangle {
                anchors.centerIn: parent
                width: 8
                height: 8
                radius: 4
                color: Theme.blue
                visible: choice.selected
            }
        }
        Column {
            x: 46
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - 60
            Text { text: choice.label; color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold }
            Text { text: choice.hint; color: Theme.textSecondary; font.pixelSize: 12; width: parent.width; elide: Text.ElideRight }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: config.homeTrigger = choice.value
        }
    }

    // Liga e desliga.
    component Toggle: Rectangle {
        id: row
        property string label
        property bool on
        signal flipped(bool value)

        Layout.fillWidth: true
        implicitHeight: 42
        radius: 10
        color: Theme.fill

        Text { x: 14; anchors.verticalCenter: parent.verticalCenter; text: row.label; color: Theme.text; font.pixelSize: 14 }
        Rectangle {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 42
            height: 24
            radius: 12
            color: row.on ? Theme.green : "#3AEBEBF5"
            Rectangle {
                x: row.on ? 20 : 2
                y: 2
                width: 20
                height: 20
                radius: 10
                color: "white"
                Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
            }
        }
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: row.flipped(!row.on)
        }
    }

    // Botão de ação.
    component ActionButton: Rectangle {
        id: btn
        property string label
        signal clicked

        implicitWidth: btnText.implicitWidth + 28
        implicitHeight: 34
        radius: 17
        color: btnArea.pressed ? "#40EBEBF5" : btnArea.containsMouse ? "#33EBEBF5" : Theme.fill
        Text { id: btnText; anchors.centerIn: parent; text: btn.label; color: Theme.text; font.pixelSize: 13 }
        MouseArea {
            id: btnArea
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: btn.clicked()
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 26

            Item { Layout.preferredHeight: 2 }

            // ---- Seção: geral ---------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                spacing: 10

                Text { text: "Geral"; color: Theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
                Toggle {
                    label: "Mostrar sobre vídeos e jogos em tela cheia"
                    on: config.overFullscreen
                    onFlipped: v => config.overFullscreen = v
                }
                Toggle {
                    label: "Iniciar com a sessão"
                    enabled: config.autostartAvailable
                    opacity: enabled ? 1 : 0.5
                    on: config.autostart
                    onFlipped: v => config.autostart = v
                }
                Toggle {
                    label: "Reduzir movimento (sem animações de escala)"
                    on: config.reduceMotionSetting
                    onFlipped: v => config.reduceMotionSetting = v
                }

                Text { Layout.topMargin: 6; text: "Monitor"; color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: [""].concat(config.screenNames())
                        Rectangle {
                            required property string modelData
                            readonly property bool selected: config.screenChoice === modelData
                            width: screenLabel.implicitWidth + 28
                            height: 34
                            radius: 17
                            color: Theme.fill
                            border.width: selected ? 1 : 0
                            border.color: Theme.blue
                            Text {
                                id: screenLabel
                                anchors.centerIn: parent
                                text: parent.modelData === "" ? "Principal do KDE" : parent.modelData
                                color: Theme.text
                                font.pixelSize: 13
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: config.screenChoice = parent.modelData
                            }
                        }
                    }
                }

                Text {
                    visible: !config.autostartAvailable
                    Layout.fillWidth: true
                    text: "O serviço não está instalado (rode cmake --install para ligar isto)."
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }
            }

            // ---- Seção: o início ------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                spacing: 10

                Text { text: "Início"; color: Theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
                Text {
                    Layout.fillWidth: true
                    text: "Um painel pequeno com hora, bateria do celular e atalhos, que abre mesmo sem música nem avisos."
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }

                Text { Layout.topMargin: 6; text: "Como abrir"; color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold }
                Choice { value: "edge"; label: "Borda ativa"; hint: "Encoste o mouse no topo central da tela" }
                Choice { value: "rest"; label: "Pílula de repouso"; hint: "Borda ativa, mais uma cápsula pequena sempre visível" }
                Choice { value: "command"; label: "Só por comando"; hint: "islet --toggle, ligado a um atalho do KDE" }

                Text { Layout.topMargin: 10; text: "O que aparece"; color: Theme.text; font.pixelSize: 14; font.weight: Font.DemiBold }
                Toggle { label: "Hora e data"; on: config.homeClock; onFlipped: v => config.homeClock = v }
                Toggle { label: "Bateria do celular"; on: config.homeBattery; onFlipped: v => config.homeBattery = v }
                Toggle { label: "Tocando agora"; on: config.homeNowPlaying; onFlipped: v => config.homeNowPlaying = v }
            }

            // ---- Seção: testar --------------------------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                spacing: 10

                Text { text: "Testar"; color: Theme.text; font.pixelSize: 18; font.weight: Font.DemiBold }
                Text {
                    Layout.fillWidth: true
                    text: "Para ver a ilha funcionando sem esperar por uma notificação de verdade."
                    color: Theme.textSecondary
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }
                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    ActionButton { label: "Abrir o início"; onClicked: settings.toggleHome() }
                    ActionButton { label: "Notificação de teste"; onClicked: settings.testNotification() }
                    ActionButton { label: "Timer de 10 s"; onClicked: settings.startTimer("10s", "teste") }
                }
            }

            // ---- Seção: filtros de notificação ---------------------------
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                spacing: 18

                Text {
                    text: "Filtros de notificação"
                    color: Theme.text
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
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
                color: Theme.textSecondary
                font.pixelSize: 12
                wrapMode: Text.WrapAnywhere
            }

            Item { Layout.preferredHeight: 12 }
        }
    }
}

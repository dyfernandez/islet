// SPDX-License-Identifier: GPL-3.0-or-later
//
// Painel de configurações do Islet: uma janela normal (a ilha em si nunca recebe teclado), em
// grupos de cartões (docs/DESIGN.md). Para uma opção nova, é só somar uma linha ao grupo.
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window

Window {
    id: win

    title: "Islet — Configurações"
    width: 520
    height: 720
    minimumWidth: 420
    minimumHeight: 360
    color: Theme.windowBackground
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
            x: 20
            width: parent.width - 40
            spacing: 20

            Item { Layout.preferredHeight: 0 }

            // ---- Início ---------------------------------------------------
            SettingsGroup {
                title: "Início"
                SettingsSegmented {
                    options: [{ value: "edge", label: "Borda ativa" },
                              { value: "rest", label: "Pílula de repouso" },
                              { value: "command", label: "Só comando" }]
                    current: config.homeTrigger
                    onPicked: v => config.homeTrigger = v
                }
                SettingsToggle { label: "Relógio e data"; on: config.homeClock; onFlipped: v => config.homeClock = v }
                SettingsToggle { label: "Bateria do celular"; on: config.homeBattery; onFlipped: v => config.homeBattery = v }
                SettingsToggle { label: "Tocando agora"; on: config.homeNowPlaying; onFlipped: v => config.homeNowPlaying = v }
                SettingsToggle { label: "Timer e foco"; on: config.homeTimers; onFlipped: v => config.homeTimers = v; last: true }
            }

            // ---- Foco -----------------------------------------------------
            SettingsGroup {
                title: "Pausa longa do foco"
                SettingsSegmented {
                    options: [{ value: "10", label: "10 min" },
                              { value: "15", label: "15 min" },
                              { value: "30", label: "30 min" }]
                    current: String(config.longBreakMinutes)
                    onPicked: v => config.longBreakMinutes = Number(v)
                }
            }

            // ---- Filtro ---------------------------------------------------
            SettingsGroup {
                title: "Filtro"
                ListEditor {
                    Layout.fillWidth: true
                    Layout.margins: Theme.space4
                    title: "Apps ignorados"
                    hint: "Não abrem a ilha nem entram no histórico. Use o nome do app como aparece na ilha."
                    items: config.ignoredApps
                    onEdited: list => config.ignoredApps = list
                }
                ListEditor {
                    Layout.fillWidth: true
                    Layout.margins: Theme.space4
                    Layout.topMargin: 0
                    title: "Títulos ignorados"
                    hint: "Ignora qualquer notificação cujo título contenha o trecho."
                    items: config.ignoredTitles
                    onEdited: list => config.ignoredTitles = list
                }
            }

            // ---- Pessoas importantes -----------------------------------------
            SettingsGroup {
                title: "Pessoas importantes"
                ListEditor {
                    Layout.fillWidth: true
                    Layout.margins: Theme.space4
                    title: "Nomes"
                    hint: "Abrem a ilha mesmo com Não Perturbe ou foco. Use o nome como aparece no aviso."
                    items: config.vipNames
                    onEdited: list => config.vipNames = list
                }
            }

            // ---- Respostas prontas -------------------------------------------
            SettingsGroup {
                title: "Respostas prontas"
                ListEditor {
                    Layout.fillWidth: true
                    Layout.margins: Theme.space4
                    title: "Botões da tela de resposta"
                    hint: "Um clique envia o texto, sem digitar. Até 4, sem vírgula; esvazie para não mostrar nenhum."
                    items: config.quickReplies
                    onEdited: list => config.quickReplies = list
                }
                SettingsButton {
                    Layout.margins: Theme.space4
                    Layout.topMargin: 0
                    label: "Restaurar as originais"
                    onClicked: config.resetQuickReplies()
                }
            }

            // ---- Tela -----------------------------------------------------
            SettingsGroup {
                title: "Tela"
                Item {
                    Layout.fillWidth: true
                    implicitHeight: monitorColumn.implicitHeight + 2 * Theme.space3
                    ColumnLayout {
                        id: monitorColumn
                        x: Theme.space4
                        y: Theme.space3
                        width: parent.width - 2 * Theme.space4
                        spacing: Theme.space2
                        Text { text: "Monitor"; color: Theme.text; font.pixelSize: Theme.fontBody }
                        Flow {
                            Layout.fillWidth: true
                            spacing: Theme.space2
                            Repeater {
                                model: [""].concat(config.screenNames())
                                Rectangle {
                                    required property string modelData
                                    readonly property bool selected: config.screenChoice === modelData
                                    width: screenLabel.implicitWidth + 28
                                    height: 28
                                    radius: 14
                                    color: selected ? "#48484A" : Theme.surfaceInner
                                    Text {
                                        id: screenLabel
                                        anchors.centerIn: parent
                                        text: parent.modelData === "" ? "Principal do KDE" : parent.modelData
                                        color: parent.selected ? Theme.text : Theme.textSecondary
                                        font.pixelSize: Theme.fontSecondary
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: config.screenChoice = parent.modelData
                                    }
                                }
                            }
                        }
                    }
                }
                SettingsToggle { label: "Mostrar sobre vídeos e jogos em tela cheia"; on: config.overFullscreen; onFlipped: v => config.overFullscreen = v }
                SettingsToggle { label: "Gestos (rolar, clique do meio, arrastar)"; on: config.gestures; onFlipped: v => config.gestures = v }
                SettingsToggle { label: "Cor de destaque do Plasma"; on: config.plasmaAccent; onFlipped: v => config.plasmaAccent = v }
                SettingsToggle { label: "Contorno na cor da capa"; on: config.coverOutline; onFlipped: v => config.coverOutline = v }
                SettingsToggle { label: "Reduzir movimento"; on: config.reduceMotionSetting; onFlipped: v => config.reduceMotionSetting = v; last: true }
            }

            // ---- Sessão ---------------------------------------------------
            SettingsGroup {
                title: "Sessão"
                SettingsToggle {
                    label: autostart.available ? "Iniciar com a sessão" : "Iniciar com a sessão (rode cmake --install para ligar)"
                    enabled: autostart.available
                    opacity: enabled ? 1 : 0.5
                    on: autostart.enabled
                    onFlipped: v => autostart.enabled = v
                    last: true
                }
            }

            // ---- Testar ---------------------------------------------------
            SettingsGroup {
                title: "Testar"
                Flow {
                    Layout.fillWidth: true
                    Layout.margins: Theme.space3
                    spacing: Theme.space2
                    SettingsButton { label: "Abrir o início"; onClicked: settings.toggleHome() }
                    SettingsButton { label: "Notificação de teste"; onClicked: settings.testNotification() }
                    SettingsButton { label: "Timer de 10 s"; onClicked: settings.startTimer("10s", "teste") }
                }
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: Theme.space1
                text: "As mudanças valem na hora. Arquivo: " + config.filePath
                color: Theme.textSecondary
                font.pixelSize: Theme.fontCaption
                wrapMode: Text.WrapAnywhere
            }

            Item { Layout.preferredHeight: 8 }
        }
    }
}

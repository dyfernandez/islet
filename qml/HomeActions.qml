// SPDX-License-Identifier: GPL-3.0-or-later
//
// Os botões Timer e Foco do Início, a linha de opções do que estiver aberto e o campo "outro".
// Só desenha e avisa o que foi escolhido.
import QtQuick

Item {
    id: view

    property string section: ""          // "", "timer" ou "focus"
    property bool customOpen: false
    signal sectionToggled(string section)
    signal timerChosen(int seconds)
    signal focusChosen(string preset)
    signal customRequested()
    signal customClosed()
    signal customStarted()

    readonly property bool isFocus: section === "focus"
    readonly property color tone: isFocus ? Theme.blue : Theme.orange

    function focusCustom() { customField.forceActiveFocus() }
    function startCustom() {
        const ok = isFocus ? focusSession.start(customField.text) : countdown.start(customField.text, "")
        if (!ok)
            return
        if (isFocus)
            config.lastFocusPreset = focusSession.preset
        view.customStarted()
    }

    // Chip de 32 px; `marked` é o último valor usado (contorno), `active` o botão aberto.
    component Chip: Rectangle {
        id: chip
        property string text
        property string icon: ""
        property color tone: Theme.text
        property bool active: false
        property bool marked: false
        property bool muted: false
        signal clicked()
        width: row.implicitWidth + 28
        height: 32
        radius: 16
        color: active ? Qt.alpha(tone, 0.18)
               : area.pressed ? Theme.trackColor : area.containsMouse ? Theme.surfaceInner2 : Theme.surfaceInner
        border.width: marked ? 1.5 : 0
        border.color: tone
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 6
            Icon {
                visible: chip.icon !== ""
                name: chip.icon
                size: 14
                color: chip.active ? chip.tone : Theme.text
                anchors.verticalCenter: parent.verticalCenter
            }
            Text {
                text: chip.text
                color: chip.active ? chip.tone : chip.muted ? Theme.textSecondary : Theme.text
                font.pixelSize: Theme.fontSecondary
                font.weight: Font.Medium
                anchors.verticalCenter: parent.verticalCenter
            }
        }
        MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: chip.clicked() }
    }

    Row {
        spacing: 8
        Chip { text: "Timer"; icon: "timer"; tone: Theme.orange; active: view.section === "timer"; onClicked: view.sectionToggled("timer") }
        Chip { text: "Foco"; icon: "target"; tone: Theme.blue; active: view.isFocus; onClicked: view.sectionToggled("focus") }
    }

    // Durações do timer.
    Row {
        y: 40
        spacing: 8
        visible: view.section === "timer" && !view.customOpen
        Repeater {
            model: [300, 600, 1500]
            Chip {
                required property int modelData
                text: (modelData / 60) + " min"
                tone: Theme.orange
                marked: config.lastTimerSeconds === modelData
                onClicked: view.timerChosen(modelData)
            }
        }
        Chip { text: "+ outro"; muted: true; onClicked: view.customRequested() }
    }

    // Ciclos do foco: trabalho + pausa.
    Row {
        y: 40
        spacing: 8
        visible: view.isFocus && !view.customOpen
        Repeater {
            model: ["25+5", "50+10", "90+15"]
            Chip {
                required property string modelData
                text: modelData.replace("+", " + ")
                tone: Theme.blue
                marked: config.lastFocusPreset === modelData
                onClicked: view.focusChosen(modelData)
            }
        }
        Chip { text: "+ outro"; muted: true; onClicked: view.customRequested() }
    }

    // "+ outro": campo de 40 com anel da cor do que está aberto, "Iniciar" e a dica embaixo.
    Item {
        y: 40
        width: parent.width
        height: 62
        visible: view.customOpen && view.section !== ""
        Rectangle {
            id: customBox
            anchors.left: parent.left
            anchors.right: startButton.left
            anchors.rightMargin: Theme.space2
            height: 40
            radius: 20
            color: Theme.surfaceInner
            border.width: customField.activeFocus ? 2 : 0
            border.color: view.tone
            TextInput {
                id: customField
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                font.pixelSize: Theme.fontBody
                clip: true
                onVisibleChanged: if (visible) { text = ""; forceActiveFocus() }
                onAccepted: view.startCustom()
                Keys.onEscapePressed: view.customClosed()
                Text {
                    visible: customField.text === ""
                    anchors.verticalCenter: parent.verticalCenter
                    text: view.isFocus ? "Trabalho + pausa, ex.: 30+5" : "Ex.: 7, 90s, 1h30, 25:00"
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontBody
                }
            }
        }
        Rectangle {
            id: startButton
            anchors.right: parent.right
            width: startLabel.implicitWidth + 36
            height: 40
            radius: 20
            color: view.isFocus ? Theme.replyBlue : view.tone
            opacity: startArea.pressed ? 0.8 : 1
            Text { id: startLabel; anchors.centerIn: parent; text: "Iniciar"; color: view.isFocus ? "white" : "black"; font.pixelSize: Theme.fontSecondary; font.weight: Font.DemiBold }
            MouseArea { id: startArea; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: view.startCustom() }
        }
        Text {
            anchors.top: customBox.bottom
            anchors.topMargin: Theme.space1 + 2
            anchors.horizontalCenter: parent.horizontalCenter
            text: "Enter inicia · Esc cancela"
            color: Theme.textSecondary
            font.pixelSize: Theme.fontCaption
        }
    }
}

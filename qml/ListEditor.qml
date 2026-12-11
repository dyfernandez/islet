// SPDX-License-Identifier: GPL-3.0-or-later
//
// Lista editável de textos em etiquetas (adicionar e remover). Usada nos filtros do painel.
// Etiqueta: altura 28, raio 14, com ✕; o "+ Adicionar" tem borda tracejada e vira um campo.

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes

ColumnLayout {
    id: editor

    property string title
    property string hint
    property var items: []
    // Emitido com a lista nova; quem usa decide onde gravar.
    signal edited(var items)

    spacing: Theme.space2

    function add() {
        // Vírgula separa itens no arquivo, então não pode fazer parte de um item.
        const text = field.text.replace(/,/g, " ").trim()
        field.clear()
        adding.value = false
        if (text === "" || items.some(x => x.toLowerCase() === text.toLowerCase()))
            return
        edited(items.concat([text]))
    }

    Text { text: editor.title; color: Theme.text; font.pixelSize: Theme.fontBody }
    Text {
        Layout.fillWidth: true
        text: editor.hint
        color: Theme.textSecondary
        font.pixelSize: 12
        wrapMode: Text.Wrap
    }

    Flow {
        Layout.fillWidth: true
        spacing: Theme.space2

        Repeater {
            model: editor.items
            delegate: Rectangle {
                required property string modelData
                required property int index
                width: tagText.implicitWidth + removeButton.width + 28
                height: 28
                radius: 14
                color: Theme.surfaceInner
                Text {
                    id: tagText
                    x: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData
                    color: Theme.text
                    font.pixelSize: Theme.fontSecondary
                }
                Icon {
                    id: removeButton
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    name: "close"
                    color: removeArea.containsMouse ? Theme.red : Theme.textSecondary
                    size: 12
                    MouseArea {
                        id: removeArea
                        anchors.fill: parent
                        anchors.margins: -8
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: editor.edited(editor.items.filter((_, i) => i !== index))
                    }
                }
            }
        }

        // "+ Adicionar": borda tracejada; ao clicar vira um campo de texto.
        Item {
            id: adding
            property bool value: false
            width: value ? 180 : addLabel.implicitWidth + 28
            height: 28
            Shape {
                anchors.fill: parent
                ShapePath {
                    strokeColor: field.activeFocus ? Theme.text : "#636366"
                    strokeWidth: 1
                    fillColor: "transparent"
                    strokeStyle: ShapePath.DashLine
                    dashPattern: [3, 3]
                    PathRectangle { x: 0.5; y: 0.5; width: adding.width - 1; height: adding.height - 1; radius: 14 }
                }
            }
            Text {
                id: addLabel
                visible: !adding.value
                anchors.centerIn: parent
                text: "+ Adicionar"
                color: Theme.textSecondary
                font.pixelSize: Theme.fontSecondary
            }
            MouseArea {
                anchors.fill: parent
                visible: !adding.value
                cursorShape: Qt.PointingHandCursor
                onClicked: { adding.value = true; field.forceActiveFocus() }
            }
            TextInput {
                id: field
                visible: adding.value
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                verticalAlignment: TextInput.AlignVCenter
                color: Theme.text
                font.pixelSize: Theme.fontSecondary
                selectionColor: "#44ffffff"
                clip: true
                onAccepted: editor.add()
                Keys.onEscapePressed: { clear(); adding.value = false }
            }
        }
    }
}

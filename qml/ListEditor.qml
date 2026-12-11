// SPDX-License-Identifier: GPL-3.0-or-later
//
// Lista editável de textos (adicionar e remover). Usada nos filtros do painel.

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ColumnLayout {
    id: editor

    property string title
    property string hint
    property string placeholder
    property var items: []
    // Emitido com a lista nova; quem usa decide onde gravar.
    signal edited(var items)

    spacing: 8

    function add() {
        // Vírgula separa itens no arquivo, então não pode fazer parte de um item.
        const text = field.text.replace(/,/g, " ").trim()
        field.clear()
        if (text === "" || items.some(x => x.toLowerCase() === text.toLowerCase()))
            return
        edited(items.concat([text]))
    }

    Text {
        text: editor.title
        color: Theme.text
        font.pixelSize: 14
        font.bold: true
    }
    Text {
        Layout.fillWidth: true
        text: editor.hint
        color: Theme.textSecondary
        font.pixelSize: 12
        wrapMode: Text.Wrap
    }

    Repeater {
        model: editor.items
        delegate: Rectangle {
            required property string modelData
            required property int index
            Layout.fillWidth: true
            implicitHeight: 34
            radius: 8
            color: Theme.fill

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.right: removeButton.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: modelData
                color: "white"
                font.pixelSize: 13
                elide: Text.ElideRight
            }
            Icon {
                id: removeButton
                anchors.right: parent.right
                anchors.rightMargin: 12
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

    Text {
        visible: editor.items.length === 0
        text: "Nenhum item."
        color: Theme.textSecondary
        font.pixelSize: 12
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        TextField {
            id: field
            Layout.fillWidth: true
            placeholderText: editor.placeholder
            color: "white"
            placeholderTextColor: Theme.textSecondary
            font.pixelSize: 13
            selectByMouse: true
            background: Rectangle {
                radius: 8
                color: Theme.fill
                border.color: field.activeFocus ? Theme.blue : Theme.hairline
            }
            onAccepted: editor.add()
        }
        Button {
            text: "Adicionar"
            onClicked: editor.add()
            contentItem: Text {
                text: parent.text
                color: "white"
                font.pixelSize: 13
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
            background: Rectangle {
                radius: 8
                color: parent.down ? "#40EBEBF5" : parent.hovered ? "#33EBEBF5" : Theme.fill
            }
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-or-later
//
// A lista de avisos recentes: fechada mostra só o mais novo, com "+N" para os outros; aberta,
// todos (até 5). Clicar numa linha a dispensa, ou abre a resposta se for uma mensagem. Só
// desenha: o que guarda e esquece os avisos é o History (src/core/history.h).
import QtQuick

Column {
    id: list

    required property var entries          // o History
    property bool open: false                // lista aberta (quem decide é quem usa)
    property bool replyActive: false         // já há uma resposta aberta: esconde o atalho de responder
    signal openRequested()
    signal replyRequested(var notification)

    spacing: 4


    Repeater {
        model: list.entries.items

        Rectangle {
            id: row
            required property var modelData
            required property int index
            visible: list.open || index === 0
            width: list.width
            height: 30
            radius: 15
            color: Theme.surfaceInner

            Rectangle {
                id: rowIconBox
                width: 20
                height: 20
                radius: 6
                color: Theme.surfaceInner2
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.verticalCenter: parent.verticalCenter

                Icon {
                    anchors.centerIn: parent
                    name: row.modelData.kind === "battery" ? "battery-low"
                          : row.modelData.kind ? "phone-incoming" : "bell"
                    filled: row.modelData.kind !== "battery"
                    color: row.modelData.kind ? Theme.red : Theme.text
                    size: 14
                    visible: rowIcon.status !== Image.Ready
                }
                Image {
                    id: rowIcon
                    anchors.fill: parent
                    anchors.margins: 1
                    source: row.modelData.icon
                    sourceSize: Qt.size(40, 40)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: false   // ícone do tema: tem que carregar na thread principal
                }
            }

            Icon {
                id: rowReply
                visible: row.modelData.reply !== null && !list.replyActive
                anchors.right: rowBadge.visible ? rowBadge.left : parent.right
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                name: "reply"
                size: 14
                z: 2
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -6
                    onClicked: list.replyRequested(row.modelData)
                }
            }

            Item {
                id: rowBadge
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                // "+N" na primeira linha fechada; "✕" (dispensar) com a lista aberta
                // ou quando só há uma notificação.
                readonly property bool isClose: list.open || list.entries.count === 1
                visible: isClose || (row.index === 0 && list.entries.count > 1)
                width: isClose ? 12 : badgeText.implicitWidth
                height: 16
                z: 2
                Text {
                    id: badgeText
                    visible: !rowBadge.isClose
                    anchors.centerIn: parent
                    text: "+" + (list.entries.count - 1)
                    color: Theme.textSecondary
                    font.pixelSize: 12
                }
                Icon {
                    visible: rowBadge.isClose
                    anchors.centerIn: parent
                    name: "close"
                    color: Theme.textSecondary
                    size: 12
                }
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -8
                    enabled: rowBadge.isClose
                    onClicked: list.entries.removeAt(row.index)
                }
            }

            Text {
                anchors.left: rowIconBox.right
                anchors.leftMargin: 8
                anchors.right: rowReply.visible ? rowReply.left : (rowBadge.visible ? rowBadge.left : parent.right)
                anchors.rightMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                textFormat: Text.PlainText
                maximumLineCount: 1
                // "Título · corpo" numa linha só.
                // Chamada perdida: diz o que é ("Chamada perdida · Mãe · número").
                text: (row.modelData.kind ? row.modelData.app + "  ·  " : "")
                      + row.modelData.title + (row.modelData.body !== "" ? "  ·  " + row.modelData.body : "")
                color: Theme.text
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    if (!list.open && list.entries.count > 1)
                        list.openRequested()
                    else if (row.modelData.reply !== null)
                        list.replyRequested(row.modelData)      // mensagem: abre a resposta
                    else
                        list.entries.removeAt(row.index)    // as outras: clicar dispensa
                }
            }
        }
    }
}

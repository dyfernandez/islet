// SPDX-License-Identifier: GPL-3.0-or-later
//
// Escolha de uma opção entre poucas, em segmentos (fundo escuro, raio 10, padding 3; o
// selecionado fica cinza). `options` é uma lista de { value, label }.
import QtQuick
import QtQuick.Layouts

Item {
    id: seg

    property var options: []
    property string current
    signal picked(string value)

    Layout.fillWidth: true
    implicitHeight: 36 + 2 * Theme.space3

    Rectangle {
        anchors.fill: parent
        anchors.margins: Theme.space3
        radius: 10
        color: Theme.surfaceInner
        Row {
            anchors.fill: parent
            anchors.margins: 3
            Repeater {
                model: seg.options
                Rectangle {
                    required property var modelData
                    readonly property bool selected: seg.current === modelData.value
                    width: parent.width / seg.options.length
                    height: parent.height
                    radius: 8
                    color: selected ? "#48484A" : "transparent"
                    Text {
                        anchors.centerIn: parent
                        text: parent.modelData.label
                        color: parent.selected ? Theme.text : Theme.textSecondary
                        font.pixelSize: Theme.fontSecondary
                        font.weight: parent.selected ? Font.DemiBold : Font.Normal
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: seg.picked(parent.modelData.value)
                    }
                }
            }
        }
    }
}

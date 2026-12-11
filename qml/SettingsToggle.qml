// SPDX-License-Identifier: GPL-3.0-or-later
//
// Uma linha do painel com um interruptor (44 x 26, verde ligado, cinza desligado).
import QtQuick
import QtQuick.Layouts

Item {
    id: row

    property string label
    property bool on
    property bool last: false          // a última linha do cartão não leva divisor
    signal flipped(bool value)

    Layout.fillWidth: true
    implicitHeight: 48

    Text {
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: knob.left
        anchors.rightMargin: Theme.space3
        anchors.verticalCenter: parent.verticalCenter
        text: row.label
        color: Theme.text
        font.pixelSize: Theme.fontBody
        elide: Text.ElideRight
    }
    Rectangle {
        id: knob
        anchors.right: parent.right
        anchors.rightMargin: Theme.space4
        anchors.verticalCenter: parent.verticalCenter
        width: 44
        height: 26
        radius: 13
        color: row.on ? Theme.green : "#48484A"
        Behavior on color { ColorAnimation { duration: motion.duration(120) } }
        Rectangle {
            x: row.on ? 20 : 2
            y: 2
            width: 22
            height: 22
            radius: 11
            color: "white"
            Behavior on x { NumberAnimation { duration: motion.duration(140); easing.type: Easing.OutCubic } }
        }
    }
    Rectangle {
        visible: !row.last
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.leftMargin: Theme.space4
        anchors.right: parent.right
        height: 1
        color: Theme.trackColor
    }
    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: row.flipped(!row.on)
    }
}

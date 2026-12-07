import QtQuick 2.9

// 每步底部的说明条：本步标题 + 学什么 + 验收
Item {
    id: footer

    property string stepTitle: ""
    property string points: ""

    height: 96

    Rectangle {
        anchors.fill: parent
        radius: 6
        color: "#0d1520"
        border.width: 1
        border.color: "#1b2836"

        Column {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
            spacing: 6

            Text {
                text: footer.stepTitle
                color: "#e6edf3"
                font.pixelSize: 13
                font.bold: true
            }
            Text {
                text: footer.points
                color: "#8fa6bb"
                font.pixelSize: 11
                lineHeight: 1.3
                wrapMode: Text.WordWrap
            }
        }
    }
}

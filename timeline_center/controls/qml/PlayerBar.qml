import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.3

// 回放控制条：无背景图标按钮，模式按钮点击后在“开始/结束”间切换。
// 图标形状由 iconName/iconActiveName 决定，颜色运行时由 image://icon 染色。
Rectangle {
    id: root
    implicitHeight: 50
    color: "#f6f8fa"

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: 7
        anchors.bottomMargin: 7
        spacing: 4

        // 回放模式（单按钮切换：空闲=三角，回放中=双杆）
        CtrlButton {
            iconName: "playback-start"
            iconActiveName: "playback-end"
            active: player.mode === 1
            onClicked: player.togglePlayback()
        }

        // 实时播放模式（单按钮切换：空闲=圆底三角，实时中=圆底方框）
        CtrlButton {
            iconName: "live-start"
            iconActiveName: "live-end"
            active: player.mode === 2
            onClicked: player.toggleLive()
        }

        // 单帧
        CtrlButton {
            iconName: "frame-back"
            onClicked: player.frameBack()
        }
        CtrlButton {
            iconName: "frame-forward"
            onClicked: player.frameForward()
        }

        // 10 秒（图标里直接写 10s）
        CtrlButton {
            iconName: "seek-back-10s"
            onClicked: player.tenSecondsBack()
        }
        CtrlButton {
            iconName: "seek-forward-10s"
            onClicked: player.tenSecondsForward()
        }

        Item { Layout.fillWidth: true }

        // 缩放调节
        CtrlButton {
            iconName: "zoom-out"
            onClicked: player.zoomOut()
        }
        Label {
            text: player.zoomText
            color: "#57606a"
            font.pixelSize: 11
            font.family: "Microsoft YaHei"
            Layout.minimumWidth: 38
            horizontalAlignment: Text.AlignHCenter
        }
        CtrlButton {
            iconName: "zoom-in"
            onClicked: player.zoomIn()
        }

        Label {
            text: player.timeText
            color: "#57606a"
            font.pixelSize: 11
            font.family: "Microsoft YaHei"
            Layout.minimumWidth: 86
            horizontalAlignment: Text.AlignRight
        }
    }
}

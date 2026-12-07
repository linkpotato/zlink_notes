import QtQuick 2.9
import QtQuick.Window 2.2

// ============================================================================
// QML 树控件 · 最小单位递进（01 拍平 → 07 主题）
//
// 学习主线：树的最小单位 = 「一行」+「拍平的一维数组」。
// 每步一个文件、可单独运行，也可以在这个窗口里按步骤条切换：
//   run.cmd demos\19_tree_steps\main.qml                全部步骤
//   run.cmd demos\19_tree_steps\Step02_Expand.qml       只跑某一步
//
// 完整实现参考：sidebar-tree/（docs/10-树状控件设计.md 是设计文档）。
// ============================================================================
Window {
    id: win

    visible: true
    width: 1220
    height: 790
    minimumWidth: 1000
    minimumHeight: 680
    color: "#0b1017"
    title: "QML 树控件 · 最小单位递进"

    property int step: 0
    property var sources: [
        "Step01_Flatten.qml",
        "Step02_Expand.qml",
        "Step03_Select.qml",
        "Step04_Search.qml",
        "Step05_Keyboard.qml",
        "Step06_Mutation.qml",
        "Step07_Style.qml"
    ]
    property var names: [
        "01 拍平",
        "02 展开",
        "03 选中",
        "04 搜索",
        "05 键盘",
        "06 增删",
        "07 主题"
    ]

    // ── 顶部步骤条 ─────────────────────────────────────────
    Row {
        id: bar
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
        height: 40
        spacing: 6

        Repeater {
            model: win.sources.length

            delegate: Rectangle {
                width: 92
                height: 36
                radius: 5
                color: win.step === index ? "#1c3a5e" : "#111b26"
                border.width: 1
                border.color: win.step === index ? "#2f81f7" : "#23303e"

                Text {
                    anchors.centerIn: parent
                    text: win.names[index]
                    color: win.step === index ? "#cfe3ff" : "#9fb2c4"
                    font.pixelSize: 12
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: win.step = index
                }
            }
        }

        Text {
            height: 36
            verticalAlignment: Text.AlignVCenter
            text: "   单独跑：" + win.sources[win.step] + "    ·    完整版见 sidebar-tree/"
            color: "#5c7085"
            font.pixelSize: 11
        }
    }

    // ── 当前步骤 ───────────────────────────────────────────
    Loader {
        anchors {
            left: parent.left; right: parent.right
            top: bar.bottom; topMargin: 8
            bottom: parent.bottom
        }
        source: win.sources[win.step]
    }
}

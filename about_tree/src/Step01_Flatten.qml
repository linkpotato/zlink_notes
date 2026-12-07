import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 01 · 拍平：树 → 一维行数组
// 最小单位第一课：树的最小单位不是"节点"，是拍平后的"一行"。
// 本步全展开（expandAll=true），先把结构看清楚；行只有 level/hasChildren 两个数字。
Item {
    id: root

    width: 1180
    height: 700

    property var rows: TreeData.flatten(TreeData.tree, {}, "", true)

    // ── 左：树列表（此刻还不可折叠）─────────────────────────
    Rectangle {
        id: treeBox
        anchors { left: parent.left; top: parent.top; bottom: footer.top; margins: 12 }
        width: 400
        radius: 6
        color: "#0c141d"
        border.width: 1
        border.color: "#1b2836"

        ListView {
            anchors.fill: parent
            anchors.margins: 8
            model: root.rows
            clip: true

            delegate: Rectangle {
                width: ListView.view.width
                height: 30
                color: "transparent"

                Text {
                    x: 10 + modelData.level * 18       // ← level 决定缩进
                    anchors.verticalCenter: parent.verticalCenter
                    text: (modelData.hasChildren ? "> " : "· ") + modelData.label
                    color: modelData.level === 0 ? "#cfe3ff" : "#9fb2c4"
                    
                    font.pixelSize: 13
                }
            }
        }
    }

    // ── 右：把"一维行数组"原样打印出来 ───────────────────────
    Rectangle {
        anchors {
            left: treeBox.right; leftMargin: 8
            right: parent.right; rightMargin: 12
            top: parent.top
            bottom: footer.top
        }
        radius: 6
        color: "#0c141d"
        border.width: 1
        border.color: "#1b2836"

        Column {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 10 }
            spacing: 2

            Text {
                text: "拍平后的一维数组（共 " + root.rows.length + " 行）"
                color: "#8fa6bb"
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                text: "level 决定缩进；id 是唯一锚点；叶子没有箭头"
                color: "#5c7085"
                font.pixelSize: 11
            }
        }

        ListView {
            anchors {
                left: parent.left; right: parent.right
                top: parent.top; topMargin: 44
                bottom: parent.bottom; bottomMargin: 8
            }
            model: root.rows
            clip: true

            delegate: Text {
                width: ListView.view.width
                height: 20
                text: index + "  " + Array(modelData.level + 1).join("    ") + modelData.id + "  (level=" + modelData.level + ")"
                color: "#7f93a6"
                font.pixelSize: 11
                font.family: "Consolas"
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 01 · 拍平：树 → 一维行数组"
        points: "· 树的最小单位不是节点，是拍平后的「一行」\n· 行只需要知道 level（缩进）和 hasChildren（箭头）\n· 本步 expandAll=true 全展开；下一步给行加上折叠能力"
    }
}

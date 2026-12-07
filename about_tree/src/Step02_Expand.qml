import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 02 · 展开/折叠：最小闭环
// 展开状态单独存 expandedMap（视图状态，不写进节点数据）；
// 点击 = 改 expandedMap → 重拍平 → 重灌 rows，没有递归显示隐藏。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({})
    property var rows: []
    property string expandedText: "（全部折叠）"

    function rebuild() {
        root.rows = TreeData.flatten(TreeData.tree, root.expandedMap, "", false)

        var s = ""
        for (var k in root.expandedMap) {
            if (root.expandedMap[k] === true)
                s += k + "\n"
        }
        root.expandedText = s === "" ? "（全部折叠）" : s
    }

    function toggle(id) {
        if (root.expandedMap[id] === true)
            root.expandedMap[id] = false
        else
            root.expandedMap[id] = true
        rebuild()
    }

    Component.onCompleted: rebuild()

    // ── 左：可折叠的树 ────────────────────────────────────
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
                    x: 8 + modelData.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (modelData.hasChildren ? (modelData.expanded ? "▾" : "▸") : "·")
                          + "  " + modelData.label
                    color: modelData.level === 0 ? "#cfe3ff" : "#9fb2c4"
                    font.pixelSize: 13
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (modelData.hasChildren)
                            root.toggle(modelData.id)
                    }
                }
            }
        }
    }

    // ── 右：观察 expandedMap 这个"视图状态" ──────────────────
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
            spacing: 4

            Text {
                text: "expandedMap（展开状态，独立于节点数据）"
                color: "#8fa6bb"
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                text: root.expandedText
                color: "#7ee787"
                font.pixelSize: 11
                font.family: "Consolas"
            }
            Text {
                anchors.topMargin: 8
                text: "为什么单独存：展开是视图状态不是数据；\n数据来自 C++ 时没法往节点里加字段；持久化只需存 id 列表。"
                color: "#5c7085"
                font.pixelSize: 11
                lineHeight: 1.3
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 02 · 展开/折叠：最小闭环"
        points: "· 点击 = 改 expandedMap → 重拍平 → 重灌 rows\n· 折叠不是 visible 切换，是重建一维数组\n· 验收：折叠父节点，子节点行从列表里消失；再展开，行原样回来"
    }
}

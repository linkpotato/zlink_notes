import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 03 · 选中与上报：selectedId 是意图，不是行号
// 选中按 id 记（唯一锚点）：折叠/搜索之后行号会变，id 不会；
// 交互只上报 activated(id, path)，上层不猜树结构。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({ "live": true, "device": true })
    property var rows: []
    property string selectedId: ""
    property string pathText: "（未选中）"

    function rebuild() {
        root.rows = TreeData.flatten(TreeData.tree, root.expandedMap, "", false)
    }

    function toggle(id) {
        root.expandedMap[id] = root.expandedMap[id] !== true
        rebuild()
    }

    function select(id) {
        root.selectedId = id
        root.pathText = TreeData.pathFor(TreeData.tree, id)   // ← 上报：id + 路径
    }

    Component.onCompleted: rebuild()

    // ── 左：树 ────────────────────────────────────────────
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
                radius: 4
                color: modelData.id === root.selectedId ? "#16324a" : "transparent"

                Text {
                    x: 8 + modelData.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (modelData.hasChildren ? (modelData.expanded ? "▾" : "▸") : "·")
                          + "  " + modelData.label
                    color: modelData.id === root.selectedId ? "#ffffff" : (modelData.level === 0 ? "#cfe3ff" : "#9fb2c4")
                    font.pixelSize: 13
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (modelData.hasChildren)
                            root.toggle(modelData.id)
                        root.select(modelData.id)          // 选中按 id，与折叠互不影响
                    }
                }
            }
        }
    }

    // ── 右：选中意图（id）与路径上报 ────────────────────────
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
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
            spacing: 8

            Text {
                text: "selectedId（意图）"
                color: "#8fa6bb"
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                text: root.selectedId === "" ? "（空）" : root.selectedId
                color: "#7ee787"
                font.pixelSize: 12
                font.family: "Consolas"
            }
            Text {
                text: "activated 上报：id + 路径"
                color: "#8fa6bb"
                font.pixelSize: 12
                font.bold: true
            }
            Text {
                text: root.pathText
                color: "#c9d6e3"
                font.pixelSize: 12
            }
            Text {
                text: "为什么不是 currentIndex：折叠/搜索会改变行号，\n只记行号必然「点开回不去」。id 是唯一锚点。"
                color: "#5c7085"
                font.pixelSize: 11
                lineHeight: 1.3
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 03 · 选中与上报：selectedId ≠ 行号"
        points: "· 选中按 id 记，高亮绑定 selectedId\n· 交互上报 activated(id, path)，上层不猜结构\n· 验收：折叠再展开后选中高亮不丢；点不同节点右侧路径跟着变"
    }
}

import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 06 · 增删节点：树的操作 = 数组操作 + 重拍平
// 加子节点 / 删节点（含子树）/ 重置，全部是"改数据 → rebuild()"；
// ListView 的 add/remove 过渡动画免费。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({ "live": true, "device": true })
    property var rows: []
    property string selectedId: ""
    property string pathText: "（未选中）"
    property string logText: "点击按钮开始…"
    property var pristine: JSON.parse(JSON.stringify(TreeData.tree))   // 初始快照，用于重置
    property var tree: TreeData.tree                                  // 本步自己的数据副本

    function rebuild() {
        root.rows = TreeData.flatten(root.tree, root.expandedMap, "", false)
    }

    function toggle(id) {
        root.expandedMap[id] = root.expandedMap[id] !== true
        rebuild()
    }

    function select(id) {
        root.selectedId = id
        root.pathText = TreeData.pathFor(root.tree, id)
    }

    function addNode() {
        var ok
        if (root.selectedId !== "")
            ok = TreeData.addChild(root.tree, root.selectedId)
        else
            ok = TreeData.addRoot(root.tree)
        if (ok) {
            root.logText = "已新增（父节点：" + (root.selectedId === "" ? "<根>" : root.selectedId) + "）"
            rebuild()
        }
    }

    function removeSelected() {
        if (root.selectedId === "")
            return
        var removed = root.pathText
        TreeData.removeNode(root.tree, root.selectedId)
        root.selectedId = ""
        root.pathText = "（未选中）"
        root.logText = "已删除：" + removed
        rebuild()
    }

    function reset() {
        root.tree = JSON.parse(JSON.stringify(root.pristine))
        root.selectedId = ""
        root.pathText = "（未选中）"
        root.logText = "已重置为初始树"
        rebuild()
    }

    Component.onCompleted: rebuild()

    // ── 左：树 + 操作按钮 ──────────────────────────────────
    Rectangle {
        id: treeBox
        anchors { left: parent.left; top: parent.top; bottom: footer.top; margins: 12 }
        width: 400
        radius: 6
        color: "#0c141d"
        border.width: 1
        border.color: "#1b2836"

        // 操作按钮条
        Row {
            id: btnRow
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8 }
            height: 32
            spacing: 6

            Rectangle {
                width: 88; height: 28; radius: 4
                color: barMouse.containsMouse ? "#172433" : "#111b26"
                border.width: 1; border.color: "#23303e"
                Text { anchors.centerIn: parent; text: "＋ 子节点"; color: "#9fb2c4"; font.pixelSize: 12 }
                MouseArea { id: barMouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.addNode() }
            }
            Rectangle {
                width: 74; height: 28; radius: 4
                color: delMouse.containsMouse ? "#172433" : "#111b26"
                border.width: 1; border.color: "#23303e"
                Text { anchors.centerIn: parent; text: "－ 删除"; color: "#ff8b8b"; font.pixelSize: 12 }
                MouseArea { id: delMouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.removeSelected() }
            }
            Rectangle {
                width: 74; height: 28; radius: 4
                color: rstMouse.containsMouse ? "#172433" : "#111b26"
                border.width: 1; border.color: "#23303e"
                Text { anchors.centerIn: parent; text: "重置"; color: "#9fb2c4"; font.pixelSize: 12 }
                MouseArea { id: rstMouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.reset() }
            }
        }

        ListView {
            anchors { left: parent.left; right: parent.right; top: btnRow.bottom; bottom: parent.bottom; margins: 8; topMargin: 6 }
            model: root.rows
            clip: true

            add: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 160 } }
            remove: Transition { NumberAnimation { property: "opacity"; to: 0; duration: 120 } }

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
                        root.select(modelData.id)
                    }
                }
            }
        }
    }

    // ── 右：统计与日志 ─────────────────────────────────────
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

            Text { text: "树统计"; color: "#8fa6bb"; font.pixelSize: 12; font.bold: true }
            Text { text: "节点总数：" + TreeData.countNodes(root.tree) + "\n当前可见行：" + root.rows.length; color: "#c9d6e3"; font.pixelSize: 12; lineHeight: 1.5 }
            Text { text: "操作日志"; color: "#8fa6bb"; font.pixelSize: 12; font.bold: true }
            Text { text: root.logText; color: "#7ee787"; font.pixelSize: 12 }
            Text {
                text: "增删 = 改数据 → rebuild()：\n· 不手动 insertRow/removeRow，状态和视图永远同步\n· 选中节点后「＋ 子节点」加到它下面，未选中加到根"
                color: "#5c7085"; font.pixelSize: 11; lineHeight: 1.4
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 06 · 增删节点：树操作 = 数组操作 + 重拍平"
        points: "· 全部入口（增/删/重置）都是改数据 → rebuild()\n· ListView 的 add/remove 过渡动画免费\n· 验收：选中「园区大门」点「＋」→ 子节点出现在它下面；点「－」删除后统计数同步减少"
    }
}

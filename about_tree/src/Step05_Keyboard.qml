import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 05 · 键盘导航：游标（currentIndex）跟随意图（selectedId）
// ↑↓ 移动游标；←→ 折叠/展开；Enter 激活。
// 注意两个东西的分工：currentIndex 是视图游标（会变），selectedId 是意图（稳定）。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({ "live": true })
    property var rows: []
    property string selectedId: "gate-c1"
    property string pathText: ""

    function rebuild(keepCursor) {
        root.rows = TreeData.flatten(TreeData.tree, root.expandedMap, "", false)

        // 游标跟随意图：重建后把 currentIndex 挪回 selectedId 所在行
        if (root.selectedId !== "") {
            for (var i = 0; i < root.rows.length; ++i) {
                if (root.rows[i].id === root.selectedId) {
                    list.currentIndex = i
                    break
                }
            }
        }
    }

    function toggle(id) {
        root.expandedMap[id] = root.expandedMap[id] !== true
        rebuild()
    }

    function selectCurrent() {
        var i = list.currentIndex
        if (i < 0 || i >= root.rows.length)
            return
        var row = root.rows[i]
        root.selectedId = row.id
        root.pathText = TreeData.pathFor(TreeData.tree, row.id)
    }

    function collapseCurrent() {
        var i = list.currentIndex
        if (i < 0 || i >= root.rows.length)
            return
        var row = root.rows[i]
        if (row.hasChildren && row.expanded) {
            root.expandedMap[row.id] = false
            rebuild()
        }
    }

    function expandCurrent() {
        var i = list.currentIndex
        if (i < 0 || i >= root.rows.length)
            return
        var row = root.rows[i]
        if (row.hasChildren && !row.expanded) {
            root.expandedMap[row.id] = true
            rebuild()
        }
    }

    Component.onCompleted: {
        rebuild()
        selectCurrent()
    }

    // ── 左：树（带键盘）────────────────────────────────────
    Rectangle {
        id: treeBox
        anchors { left: parent.left; top: parent.top; bottom: footer.top; margins: 12 }
        width: 400
        radius: 6
        color: "#0c141d"
        border.width: 1
        border.color: "#1b2836"

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: 8
            model: root.rows
            clip: true
            focus: true

            highlight: Rectangle {
                color: "#12222f"
                radius: 4
            }
            highlightFollowsCurrentItem: true

            Keys.onUpPressed: {
                if (list.currentIndex > 0)
                    list.currentIndex -= 1
            }
            Keys.onDownPressed: {
                if (list.currentIndex < root.rows.length - 1)
                    list.currentIndex += 1
            }
            Keys.onLeftPressed: root.collapseCurrent()
            Keys.onRightPressed: root.expandCurrent()
            Keys.onReturnPressed: root.selectCurrent()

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
                    onClicked: {
                        list.forceActiveFocus()
                        list.currentIndex = index
                        root.selectCurrent()
                    }
                }
            }
        }
    }

    // ── 右：键位说明 ───────────────────────────────────────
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

            Text { text: "键盘导航"; color: "#8fa6bb"; font.pixelSize: 12; font.bold: true }
            Text { text: "↑ ↓   移动游标（currentIndex）\n← →   折叠 / 展开当前行\nEnter  激活当前行（selectedId + path）"; color: "#c9d6e3"; font.pixelSize: 12; lineHeight: 1.5 }
            Text { text: "当前意图："; color: "#8fa6bb"; font.pixelSize: 12; font.bold: true }
            Text { text: root.pathText; color: "#7ee787"; font.pixelSize: 12 }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 05 · 键盘导航：游标跟随意图"
        points: "· currentIndex 是视图游标，selectedId 是意图——重建后游标自动挪回意图所在行\n· ←→ 复用折叠/展开，Enter 复用选中\n· 验收：先选中「通道 01」，再折叠/展开它上面的父级，高亮不丢"
    }
}

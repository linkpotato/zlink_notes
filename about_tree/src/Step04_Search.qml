import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 04 · 搜索：filter 进拍平函数，命中路径强制展开
// 搜索不是遍历 Item，是"带过滤条件重新拍平"；
// 命中的父级强制展开，否则结果藏在折叠的枝里看不见。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({})
    property var rows: []
    property string filterText: ""

    function rebuild() {
        root.rows = TreeData.flatten(TreeData.tree, root.expandedMap, root.filterText, false)
    }

    function toggle(id) {
        root.expandedMap[id] = root.expandedMap[id] !== true
        rebuild()
    }

    Component.onCompleted: rebuild()

    // ── 左：搜索框 + 树 ────────────────────────────────────
    Rectangle {
        id: treeBox
        anchors { left: parent.left; top: parent.top; bottom: footer.top; margins: 12 }
        width: 400
        radius: 6
        color: "#0c141d"
        border.width: 1
        border.color: "#1b2836"

        // 搜索框
        Rectangle {
            id: searchBox
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 8 }
            height: 32
            radius: 5
            color: "#0a121a"
            border.width: 1
            border.color: root.filterText !== "" ? "#2f81f7" : "#23303e"

            Text {
                visible: root.filterText === ""
                text: "搜索：通道 / 用户 / 检索…"
                color: "#4a5b6c"
                font.pixelSize: 12
                anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
            }

            TextInput {
                id: input
                anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 10 }
                color: "#c9d6e3"
                font.pixelSize: 12
                selectByMouse: true
                onTextChanged: {
                    root.filterText = text
                    root.rebuild()
                }
            }
        }

        ListView {
            anchors { left: parent.left; right: parent.right; top: searchBox.bottom; bottom: parent.bottom; margins: 8; topMargin: 6 }
            model: root.rows
            clip: true

            delegate: Rectangle {
                width: ListView.view.width
                height: 30
                radius: 4
                color: modelData.hit ? "#1c2a1c" : "transparent"

                Text {
                    x: 8 + modelData.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (modelData.hasChildren ? (modelData.expanded ? "▾" : "▸") : "·")
                          + "  " + modelData.label
                    color: modelData.hit ? "#7ee787" : (modelData.level === 0 ? "#cfe3ff" : "#9fb2c4")
                    font.pixelSize: 13
                    font.bold: modelData.hit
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

    // ── 右：说明 ───────────────────────────────────────────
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
                text: "当前过滤：" + (root.filterText === "" ? "（无）" : "\"" + root.filterText + "\"")
                color: "#8fa6bb"
                font.pixelSize: 12
            }
            Text {
                text: "匹配 " + root.rows.length + " 行"
                color: "#c9d6e3"
                font.pixelSize: 12
            }
            Text {
                text: "搜索的三个规则（都在 flatten 里）：\n1. 自身或子孙命中才保留（subtreeMatches）\n2. 命中路径强制展开，结果不藏在折叠枝里\n3. hit 标记只高亮真正命中的那行"
                color: "#5c7085"
                font.pixelSize: 11
                lineHeight: 1.4
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 04 · 搜索：过滤是「带条件的重新拍平」"
        points: "· 输入任意文字，树实时过滤并强制展开命中路径\n· 绿色 = 真正命中的行；父级被保留但不标绿\n· 验收：搜「通道」→ 只剩园区大门/仓库北门两支，通道行全亮"
    }
}

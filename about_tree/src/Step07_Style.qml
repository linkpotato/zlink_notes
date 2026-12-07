import QtQuick 2.9
import "TreeData.js" as TreeData

// Step 07 · 皮肤化：颜色全部走主题对象 + 行加徽标
// 行的结构不变，只把颜色/徽标做成数据——最小单位"行"到此定型：
//   缩进 = level，箭头 = expanded/hasChildren，徽标 = badge，颜色 = 主题对象。
Item {
    id: root

    width: 1180
    height: 700

    property var expandedMap: ({ "live": true, "device": true, "playback": true })
    property var rows: []
    property string selectedId: "gate-c1"
    property string pathText: ""
    property bool dark: true

    property var darkColors: {
        "bg": "#0b1017", "panel": "#0c141d", "border": "#1b2836",
        "rowSel": "#16324a", "rowHover": "#12222f", "text": "#c9d6e3",
        "textStrong": "#e6edf3", "sub": "#5c7085", "accent": "#2f81f7",
        "badgeBg": "#1c3a5e", "badgeText": "#cfe3ff"
    }
    property var lightColors: {
        "bg": "#f2f5f8", "panel": "#ffffff", "border": "#d7dee5",
        "rowSel": "#dbeafe", "rowHover": "#e8eef4", "text": "#2c3a48",
        "textStrong": "#14202b", "sub": "#7a8a99", "accent": "#2f81f7",
        "badgeBg": "#dbeafe", "badgeText": "#1c5fd6"
    }
    property var c: root.dark ? root.darkColors : root.lightColors

    function rebuild() {
        root.rows = TreeData.flatten(TreeData.tree, root.expandedMap, "", false)
    }

    function toggle(id) {
        root.expandedMap[id] = root.expandedMap[id] !== true
        rebuild()
    }

    function select(id) {
        root.selectedId = id
        root.pathText = TreeData.pathFor(TreeData.tree, id)
    }

    Component.onCompleted: {
        rebuild()
        select(root.selectedId)
    }

    Rectangle {
        anchors.fill: parent
        color: root.c.bg
    }

    // ── 左：树 ────────────────────────────────────────────
    Rectangle {
        id: treeBox
        anchors { left: parent.left; top: parent.top; bottom: footer.top; margins: 12 }
        width: 400
        radius: 6
        color: root.c.panel
        border.width: 1
        border.color: root.c.border

        ListView {
            anchors.fill: parent
            anchors.margins: 8
            model: root.rows
            clip: true

            delegate: Rectangle {
                width: ListView.view.width
                height: 30
                radius: 4
                color: modelData.id === root.selectedId ? root.c.rowSel
                     : (rowMouse.containsMouse ? root.c.rowHover : "transparent")

                Text {
                    x: 8 + modelData.level * 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: (modelData.hasChildren ? (modelData.expanded ? "▾" : "▸") : "·")
                          + "  " + modelData.label
                    color: modelData.id === root.selectedId ? root.c.textStrong
                         : (modelData.level === 0 ? root.c.accent : root.c.text)
                    font.pixelSize: 13
                }

                // 徽标：数据里的 badge 数字，行只负责画
                Rectangle {
                    visible: modelData.badge > 0
                    anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter }
                    width: badgeText.implicitWidth + 12
                    height: 16
                    radius: 8
                    color: root.c.badgeBg
                    Text {
                        id: badgeText
                        anchors.centerIn: parent
                        text: modelData.badge
                        color: root.c.badgeText
                        font.pixelSize: 10
                    }
                }

                MouseArea {
                    id: rowMouse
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

    // ── 右：主题开关与说明 ─────────────────────────────────
    Rectangle {
        anchors {
            left: treeBox.right; leftMargin: 8
            right: parent.right; rightMargin: 12
            top: parent.top
            bottom: footer.top
        }
        radius: 6
        color: root.c.panel
        border.width: 1
        border.color: root.c.border

        Column {
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 12 }
            spacing: 8

            Text { text: "主题（颜色全部走 c 对象）"; color: root.c.textStrong; font.pixelSize: 12; font.bold: true }

            Rectangle {
                width: 96; height: 30; radius: 5
                color: themeMouse.containsMouse ? root.c.rowHover : root.c.panel
                border.width: 1; border.color: root.c.accent
                Text { anchors.centerIn: parent; text: root.dark ? "切到浅色" : "切到深色"; color: root.c.accent; font.pixelSize: 12 }
                MouseArea { id: themeMouse; anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                    onClicked: { root.dark = !root.dark } }
            }

            Text { text: "当前选中："; color: root.c.sub; font.pixelSize: 12 }
            Text { text: root.pathText; color: root.c.accent; font.pixelSize: 12 }

            Text {
                text: "行已定型：\n  缩进 = level\n  箭头 = expanded / hasChildren\n  徽标 = badge（数据给数字，行只负责画）\n  颜色 = 主题对象 c（换肤零改动）"
                color: root.c.sub
                font.pixelSize: 11
                lineHeight: 1.4
            }
        }
    }

    StepFooter {
        id: footer
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 12 }
        stepTitle: "Step 07 · 皮肤化：最小单位「行」到此定型"
        points: "· 颜色全部绑定主题对象，明暗切换零改动\n· badge 数字来自数据，行只负责画\n· 验收：切浅色后所有颜色一起变；通道 01 的徽标显示 3"
    }
}

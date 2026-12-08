import QtQuick 2.9

// 树视图：只负责渲染，数据与逻辑全在 C++ 的 TreeController。
//
// 三件事：
//   model  ← controller.model（C++ 拍平后的 QAbstractListModel）
//   点击   → controller.toggle(id) / controller.activate(id)（Q_INVOKABLE）
//   缩进/箭头/高亮/徽标 ← model 的角色（id/label/level/expanded/hasChildren/selected/badge）
//
// 这里没有任何业务逻辑——这行是谁、为什么高亮，QML 全不知道，也不该知道。
Item {
    id: root

    Rectangle {
        anchors.fill: parent
        color: "#0c141d"
    }

    ListView {
        anchors {
            left: parent.left; right: parent.right
            top: parent.top
            bottom: statusBar.top
            margins: 8
        }
        model: controller.model
        clip: true

        delegate: Rectangle {
            width: ListView.view.width
            height: 30
            radius: 4
            color: model.selected ? "#16324a" : "transparent"

            Text {
                x: 8 + model.level * 18
                anchors.verticalCenter: parent.verticalCenter
                text: (model.hasChildren ? (model.expanded ? "▾" : "▸") : "·")
                      + "  " + model.label
                color: model.selected ? "#ffffff"
                     : (model.level === 0 ? "#cfe3ff" : "#9fb2c4")
                font.pixelSize: 13
            }

            // 徽标：数字来自 C++ 数据，QML 只负责画
            Rectangle {
                visible: model.badge > 0
                anchors {
                    right: parent.right; rightMargin: 8
                    verticalCenter: parent.verticalCenter
                }
                width: badgeText.implicitWidth + 12
                height: 16
                radius: 8
                color: "#1c3a5e"

                Text {
                    id: badgeText
                    anchors.centerIn: parent
                    text: model.badge
                    color: "#cfe3ff"
                    font.pixelSize: 10
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    // QML → C++：两个动作，都只是"上报意图"
                    if (model.hasChildren)
                        controller.toggle(model.id)     // 展开/折叠
                    controller.activate(model.id)       // 选中 + 上报
                }
            }
        }
    }

    // ── 底部状态条：QML 侧数据流的活例子 ─────────────────────
    // 这两行是 Q_PROPERTY 的绑定：
    //   READ visibleRows / totalNodes 取值；
    //   NOTIFY treeChanged 一发，绑定自动重新求值——无需手动刷新。
    // 展开/折叠、增删节点时，观察这两个数字跟着变。
    Rectangle {
        id: statusBar
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 30
        color: "#0a121a"

        Text {
            anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
            text: "可见行 " + controller.visibleRows + " · 节点总数 " + controller.totalNodes
            color: "#8fa6bb"
            font.pixelSize: 11
        }
    }
}

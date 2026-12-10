import QtQuick 2.9
import QtQuick.Controls 2.2

// 无背景图标按钮：图标通过 image://icon 运行时染色，只保留一份单色 SVG 轮廓。
Button {
    id: control

    property bool active: false
    property string iconName            // 空闲形状名
    property string iconActiveName      // 激活形状名（空 = 同 iconName）
    property color iconColor: "#3d444d"
    property color iconActiveColor: "#0969da"

    readonly property bool lit: active || checked
    readonly property string shape: (lit && iconActiveName.length > 0) ? iconActiveName : iconName
    readonly property string hex: (lit ? iconActiveColor : iconColor).toString().slice(1)

    implicitHeight: 30
    implicitWidth: 40
    padding: 0
    background: null

    opacity: enabled ? (hovered ? 0.72 : 1.0) : 0.32

    contentItem: Item {
        implicitWidth: 24
        implicitHeight: 24

        Image {
            anchors.fill: parent
            visible: control.iconName.length > 0
            source: "image://icon/" + control.shape + "/" + control.hex
            sourceSize.width: 24
            sourceSize.height: 24
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: false
        }
    }
}

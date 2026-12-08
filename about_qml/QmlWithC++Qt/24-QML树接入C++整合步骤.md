# 24 · QML 树接入 C++ 整合步骤

把 [demos/20_tree_widgets](../demos/20_tree_widgets/) 从零到跑通的完整过程整理成 8 步，
每步带「关键代码 + 验收」，照着做就能把任意 QML 树（[19_tree_steps](../demos/19_tree_steps/)、
[sidebar-tree](../sidebar-tree/)）接进自己的 C++ Widgets 工程。

> 三条主线：**数据在 C++**（源数据 + 拍平 + 状态）、**QML 只渲染**、
> **交互走 Q_INVOKABLE + 信号**。部署和元类型注册是两大坑，见第 7、8 步。

---

## 0. 前置：工程骨架（CMake）

```cmake
find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets Quick QuickWidgets)   # ← 三个组件缺一不可
set(CMAKE_AUTORCC ON)          # qrc 打包（VS/CMake 通用）
qt5_wrap_cpp(APP_MOC ${APP_HEADERS})
add_executable(demo WIN32 ${APP_SOURCES} ${APP_HEADERS} ${APP_MOC} app/qml.qrc)
target_link_libraries(demo PRIVATE Qt5::Widgets Qt5::Quick Qt5::QuickWidgets)
```

**验收**：`build.cmd` 出 exe，空窗口能起。

## 1. 数据层：源数据 + 拍平（TreeController::seed / flattenInto）

- 源数据是**嵌套结构**（真机 = SDK 设备树回调填进 `m_nodes`）；
- 拍平函数把“当前展开态下的可见节点”压成一维 `QVector<FlatRow>`；
- 行只有 7 个字段：`id/label/level/expanded/hasChildren/selected/badge`。

```cpp
void TreeController::flattenInto(const QList<TreeNode>& nodes, int level, QVector<FlatRow>& out) const {
    for (const TreeNode& n : nodes) {
        const bool hasKids = !n.children.isEmpty();
        const bool open = hasKids && m_expanded.value(n.id, false);
        FlatRow row; row.id = n.id; row.label = n.label; row.level = level;
        row.expanded = open; row.hasChildren = hasKids;
        row.selected = (n.id == m_selectedId); row.badge = n.badge;
        out << row;
        if (hasKids && open) flattenInto(n.children, level + 1, out);
    }
}
```

**验收**：断点看 `rows` 数量与展开状态一致。

## 2. 模型层：QAbstractListModel（TreeModel）

- `data()` 按角色返回字段；`roleNames()` 是 **C++ 角色名 → QML 属性名** 的桥：

```cpp
QHash<int, QByteArray> TreeModel::roleNames() const {
    names[IdRole] = "id"; names[LabelRole] = "label"; names[LevelRole] = "level";
    names[ExpandedRole] = "expanded"; names[HasChildrenRole] = "hasChildren";
    names[SelectedRole] = "selected"; names[BadgeRole] = "badge";
}
```

- 教学版 `setRows()` 用 `beginResetModel/endResetModel` 整表刷新；工程版改增量。

**验收**：QML 里能写 `model.level`（不是 `modelData.level`）。

## 3. 接口层：Q_PROPERTY + Q_INVOKABLE + 信号（TreeController）

```cpp
Q_PROPERTY(QAbstractItemModel* model READ model CONSTANT)   // QML: controller.model
Q_PROPERTY(int visibleRows READ visibleRows NOTIFY treeChanged)

Q_INVOKABLE void toggle(const QString& id);      // QML 点击 → 展开/折叠
Q_INVOKABLE void activate(const QString& id);    // QML 点击 → 选中 + 上报

signals:
    void activated(const QString& id, const QString& path);   // → C++ 面板
    void treeChanged();                                       // → 统计刷新
```

**★ 坑（必须做）**：`QAbstractItemModel*` 不是内置元类型，`main()` 里先注册：

```cpp
qRegisterMetaType<QAbstractItemModel*>("QAbstractItemModel*");
```

不注册的症状：窗口正常、树**一行都没有**，stderr 打
`QMetaProperty::read: Unable to handle unregistered datatype 'QAbstractItemModel*'`。

**验收**：QML 能读到 `controller.model`。

## 4. 视图层：Tree.qml（零业务逻辑）

```qml
ListView {
    model: controller.model
    delegate: Rectangle {
        Text { x: 8 + model.level * 18
               text: (model.hasChildren ? (model.expanded ? "▾" : "▸") : "·") + "  " + model.label
               color: model.selected ? "#ffffff" : "#9fb2c4" }
        MouseArea { onClicked: {
            if (model.hasChildren) controller.toggle(model.id)
            controller.activate(model.id)
        } }
    }
}
```

打包：`app/qml.qrc` 里 `<file>qml/Tree.qml</file>`，加载路径 `qrc:/qml/Tree.qml`。

**验收**：`qmllint` 无错；资源在 exe 里（VS 生成目录有 `qrc_qml.cpp.obj`）。

## 5. 组装层：QQuickWidget 注入（MainWindow）

```cpp
m_quick = new QQuickWidget(this);
m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);

// 顺序：先注入 context property，再 setSource（反了会 ReferenceError）
m_quick->rootContext()->setContextProperty(QStringLiteral("controller"), m_controller);
m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/Tree.qml")));
```

**验收**：启动后左侧出现树。

## 6. 双向交互接线

```cpp
// QML → C++：信号上报表
connect(m_controller, &TreeController::activated, this, &MainWindow::onActivated);
connect(m_controller, &TreeController::treeChanged,  this, &MainWindow::refreshStats);

// C++ → QML：按钮反向驱动（QML 靠模型自动刷新）
connect(expandBtn, &QPushButton::clicked, m_controller, &TreeController::expandAll);
connect(pickBtn,   &QPushButton::clicked, this, [this] {
    m_controller->activate(QStringLiteral("gate-c1"));
});
```

**验收**：点树行 → 右侧面板变；点「C++ 选中通道01」→ QML 高亮跳过去。

## 7. 运行与部署（两套环境）

| 环境 | 命令 |
|---|---|
| MinGW（本仓 build.cmd） | `build.cmd` → `run.cmd`（自动补 PATH） |
| VS 打开文件夹（x64-Debug） | F5 前部署一次： |

```bat
cd /d <工程>\out\build\x64-debug
D:\SoftWare\Qt\5.9.4\msvc2017_64\bin\windeployqt.exe --debug ^
  --qmldir <源码>\app\qml tree-widgets-demo.exe
```

Debug 版三个必查项：`platforms\qwindowsd.dll`、`QtQuick.2\qtquick2plugind.dll`、
Debug CRT（`vcruntime140d/msvcp140d/ucrtbased.dll`）。Release 去掉 `--debug`，CRT 走 vcredist。

**验收**：直接双击 exe 能起、能见树。

## 8. 排错速查（按出现顺序查）

| 现象 | 原因 | 修 |
|---|---|---|
| `could not find or load the qt platform plugin` | Debug 版缺 `qwindowsd.dll`（Release 的 `qwindows.dll` 不认） | 第 7 步 windeployqt `--debug` |
| `module "QtQuick" is not installed` | QML 运行时没部署 | windeployqt 加 `--qmldir` |
| 窗口正常但树空 + `unregistered datatype 'QAbstractItemModel*'` | 未注册元类型 | 第 3 步 `qRegisterMetaType` |
| `qrc:/qml/Tree.qml: No such file` | qrc 没编进去 | VS 加现有项 `app\qml.qrc`；CMake 确认 AUTORCC |
| QML 报 `controller is not defined` | context property 顺序反了 | 先 `setContextProperty` 再 `setSource` |
| 点树没反应 | 没连 signal / delegate 没调 INVOKABLE | 第 6 步两个 connect |

---

## 对照：与纯 QML 版（19）的映射

| 19_tree_steps（纯 QML） | 20_tree_widgets（C++ 接入） |
|---|---|
| `TreeData.js` 数据 | `TreeController::seed()` |
| `flatten()` | `TreeController::flattenInto()` |
| `expandedMap`（QML var） | `QHash<QString,bool>` |
| `ListModel` + JS 数组 | `QAbstractListModel` |
| QML 信号上报 | `activated` 信号 + `connect` |

完整命令见 [docs/23-常用命令速查.md](23-常用命令速查.md)。

# 20 · QML 树接入 C++ Widgets（数据交互 + 动作交互）

把 [19_tree_steps](../19_tree_steps/) 里的 QML 树接进 C++ Widgets 工程：
**树的数据、拍平、展开/选中状态全部放在 C++ 侧**，QML 只渲染；两侧动作互相驱动。

## 跑起来

```bat
cd demos\20_tree_widgets
build.cmd      :: CMake + MinGW → build\tree-widgets-demo.exe
run.cmd
```

界面：左 = `QQuickWidget` 挂 QML 树；右 = 纯 C++ 面板（选中信息、统计、重命名、增删、反向选中）。

## 结构

```
main.cpp            入口：建 TreeController → MainWindow 注入 QML 上下文
app/
  MainWindow.*      QQuickWidget（左）+ C++ 面板（右）；双向 connect 的总线
  TreeController.*  业务层：源数据(嵌套) + 拍平 + expandedMap + selectedId + 增删改
  TreeModel.*       QAbstractListModel：把拍平行暴露成 QML 可绑定的 model
  qml/Tree.qml      视图：ListView + delegate，零业务逻辑（qrc 打包）
```

**拍平放在 C++**：真机上设备树来自 SDK 回调，数据源头本就在 C++；QML 拿到的是
"每行需要什么"（id/label/level/expanded/hasChildren/selected/badge），不用知道树长什么样。

## 数据交互（C++ → QML）

| 通道 | 实现 |
|---|---|
| 树内容 | `TreeController::model` 属性（`QAbstractListModel`，角色名见 `TreeModel::roleNames`） |
| 展开/选中变化 | `rebuild()` 整表 reset（教学版；工程版改 `dataChanged/insertRows` 增量） |
| 统计 | `visibleRows` / `totalNodes` 属性 + `treeChanged` 信号 → 右侧面板实时刷新 |
| 注入 | `m_quick->rootContext()->setContextProperty("controller", m_controller)` |

## 动作交互（双向）

| 方向 | 实现 |
|---|---|
| QML → C++ | delegate 点击调 `controller.toggle(id)` / `controller.activate(id)`（`Q_INVOKABLE`） |
| C++ → C++ | `activate` 内部 `emit activated(id, path)` → 右侧面板显示 |
| C++ → QML | 右侧按钮调 `expandAll/collapseAll/addChildTo/removeSelected/renameSelected/activate` → QML 自动刷新 |

## 对照 19（纯 QML 版）看差异

| | 19_tree_steps | 20_tree_widgets |
|---|---|---|
| 数据源 | `TreeData.js`（QML 侧） | C++ `TreeController::seed()` |
| 拍平 | JS `flatten()` | C++ `flattenInto()` |
| 展开状态 | QML `expandedMap` | C++ `QHash<QString,bool>` |
| 视图 | `ListModel` + JS 数组 | `QAbstractListModel` |
| 交互上报 | QML 信号 | `activated` 信号 → C++ 面板 |

## 扩展点

- 搜索/键盘导航：逻辑照搬 19 的 Step04/05，放在 `TreeController` 里（加 `filter` 参数即可）；
- 真机数据：把 `seed()` 换成 SDK 设备树回调 → `rebuild()`；
- 增量更新：`rebuild()` 的整表 reset 换成 `dataChanged/insertRows/removeRows`；
- 大列表性能：QML 端 `ListView` 已虚拟化，瓶颈只在拍平（O(n)，无碍）。

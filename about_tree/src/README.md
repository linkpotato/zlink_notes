# 19 · QML 树控件 · 最小单位递进（实践包）

**主线一句话：树的最小单位不是“节点”，是「一行」+「拍平的一维数组」。**

7 个步骤，每步一个独立 `.qml`，从最小闭环开始，一步步补全成完整树控件。
完整版参考 [sidebar-tree](../sidebar-tree/)（设计文档：[docs/10](../docs/10-树状控件设计.md)）。

## 跑起来

```bat
run.cmd demos\19_tree_steps\main.qml                :: 步骤条切换全部 7 步
run.cmd demos\19_tree_steps\Step02_Expand.qml       :: 只跑某一步（推荐：每步单独玩）
```

## 七步路线

| 步 | 文件 | 补上什么 | 验收 |
|---|---|---|---|
| 01 | Step01_Flatten.qml | **拍平**：树 → 一维行数组，`level` 决定缩进 | 右侧能看到数组与行号、level 对应 |
| 02 | Step02_Expand.qml | **展开/折叠**：`expandedMap` 独立存，点行重拍平 | 折叠后子行消失、再展开原样回来 |
| 03 | Step03_Select.qml | **选中与上报**：`selectedId`（意图）≠ 行号，上报 id+path | 折叠/展开后高亮不丢，右侧路径跟着变 |
| 04 | Step04_Search.qml | **搜索**：过滤 = 带条件重拍平，命中路径强制展开 | 搜“通道”，两支全开、命中行标绿 |
| 05 | Step05_Keyboard.qml | **键盘**：↑↓ 游标、←→ 折叠展开、Enter 激活 | 选中后折叠父级再展开，高亮仍在 |
| 06 | Step06_Mutation.qml | **增删节点**：改数据 → rebuild，add/remove 动画免费 | 「＋/－/重置」三按钮与统计联动 |
| 07 | Step07_Style.qml | **皮肤化**：颜色全走主题对象 + 徽标 badge | 明暗切换一键生效，徽标跟随数据 |

## 三个最小单位（贯穿全过程的记忆点）

```
节点对象  { id, label, children? }        ← id 是唯一锚点（展开/选中/搜索全靠它）
拍平行    { id, label, level, expanded, hasChildren, hit, badge }
视图状态  expandedMap（独立于节点数据）+ selectedId（独立于行号）
```

行（delegate）只被允许知道三个数字：`level`（缩进）、`expanded`（箭头）、`hasChildren`（有没有箭头）。
它不持有子节点引用、不递归、不碰业务数据。

## 实践建议（每步照这个玩）

1. 先单独跑该步，按「验收」列玩一遍；
2. **改一处**再看效果，比如：
   - Step01：把缩进 `18` 改成 `24`；
   - Step02：把初始 `expandedMap` 加上 `{ "playback": true }`；
   - Step03：点叶子也选中，改成只有叶子能选中；
   - Step04：把搜索改成只匹配 `id`；
   - Step05：加 `Home/End` 跳首尾；
   - Step06：删除前加“有子节点需二次确认”的规则；
   - Step07：加第三个主题（蓝紫配色）；
3. 把 7 步的成果合起来，对照 [sidebar-tree](../sidebar-tree/) 看还差什么（真实工程多了：模块化 qmldir、Canvas 图标、C++ 模型接入）。

## 数据

[TreeData.js](TreeData.js) 里是监控场景的示例树 + 全部纯函数（`flatten`/`subtreeMatches`/`pathFor`/`countNodes`/`addChild`/`removeNode`）。
刻意不用 `.pragma library`：每个 Step 各拿一份干净副本，改动互不污染。

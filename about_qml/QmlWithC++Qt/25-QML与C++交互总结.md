# 25 · QML 与 C++ 交互总结（注册、数据、动作、信号）

一份按“**什么时候用哪种**”组织的速查 + 对比，例子全部取自本仓：
[demos/20_tree_widgets](../demos/20_tree_widgets/)（最小完整例）、
[demos/09_cpp](../demos/09_cpp/)（C++ 模型）、[monitor-demo](../monitor-demo/)（QmlBridge 实际工程）。

---

## 0. 先记住总图

```
                ┌──────────── C++ ────────────┐        ┌──────── QML ────────┐
  数据:        │ 属性 / model（Q_PROPERTY、   │──────▶│ 绑定 text: ctrl.x     │
  C++ → QML    │        QAbstractListModel）  │        │ model: ctrl.model     │
                └────────────────────────────┘        └───────────────────────┘
                ┌────────────────────────────┐        ┌───────────────────────┐
  动作:        │ 槽 / Q_INVOKABLE 方法       │◀──────│ ctrl.toggle(id)        │
  QML → C++    │ 信号                          │        │ MouseArea.onClicked    │
                └────────────────────────────┘        └───────────────────────┘
                ┌────────────────────────────┐        ┌───────────────────────┐
  事件:        │ emit changed()              │──────▶│ onChanged: {...}       │
  C++ → QML    │ NOTIFY（属性变更）           │        │ Connections { }        │
                └────────────────────────────┘        └───────────────────────┘
```

三条通道的名字：**属性/模型（数据）、Q_INVOKABLE（调用）、信号（通知）**。

---

## 1. 注册：把 C++ 类型/对象“介绍”给 QML（4 种方式）

| 方式 | 语法 | QML 侧用法 | 场景 |
|---|---|---|---|
| **上下文属性**（最常用） | `rootContext()->setContextProperty("controller", obj)` | 全局直接用 `controller.xxx` | 少量“服务对象”：控制器、桥 |
| **注册类型** | `qmlRegisterType<MyItem>("MyApp", 1, 0, "MyItem")` | `import MyApp 1.0` 后 `MyItem { }` | QML 要 **new** 的可视/数据组件 |
| **注册单例** | `qmlRegisterSingletonType<Theme>(...)` 或单例工厂 | `import` 后直接用 | 全局唯一：主题、配置、工具 |
| **注册不可创建** | `qmlRegisterUncreatableType<Enums>(...)` | 只能用枚举/静态 | 枚举、只读类型 |

**关键规则**：对象经 `setContextProperty` 交出去后，**所有权仍在 C++**（parent 用 C++ 侧对象，
QML 只持有引用不 delete）；上下文属性要在 `setSource()` **之前**设置，否则 QML 一加载就
`xxx is not defined`。

## 2. 属性（Q_PROPERTY）：C++ → QML 的单值数据

```cpp
// C++ 侧
Q_PROPERTY(int visibleRows READ visibleRows NOTIFY treeChanged)
//        类型  名(QML 可见)   读函数        变更信号（QML 绑定靠它刷新）
```

```qml
// QML 侧：绑定 + 自动刷新
Text { text: "可见行 " + controller.visibleRows }   // treeChanged 一发，自动重算
```

> 活的例子：demo 20 的 `Tree.qml` 底部状态条就绑了这两行
> （`可见行 N · 节点总数 M`），展开/折叠、增删节点时观察它自动变化。

**规则**：

- 不带 `NOTIFY`：QML 读一次就永远不更新（**最常见的“数据不刷新”原因**）；
- 类型必须是 QML 认识的：`int/real/bool/QString/QVariant/QObject*/QVariantList…`；
- 裸指针型（`QAbstractItemModel*`、自定义 `Foo*`）要先注册元类型（见第 5 节）。

### 2.1 绑定方向：默认单向，双向要“三件齐”

`Q_PROPERTY` 本身不决定方向，方向由配了哪些成分决定：

| 成分 | 提供的能力 | 方向 |
|---|---|---|
| `READ xxx` | QML 能读 | C++ → QML |
| `NOTIFY sig` | 值变了主动通知 QML 重新求值绑定 | C++ → QML |
| `WRITE setXxx` | QML 能赋值 | QML → C++ |

三种形态：

```
① 只读（demo 20 就是这种）：    READ + NOTIFY
   C++ ──值/通知──▶ QML          QML 只能读；改状态走 Q_INVOKABLE 发意图

② 可写属性（手工双向）：        READ + WRITE + NOTIFY
   QML ──赋值──▶ C++（调 setName）→ 你在 WRITE 里 emit 通知 → QML 绑定刷新

③ 动作接口：                    Q_INVOKABLE，不走属性
   QML ──toggle(id)──▶ C++       状态全在 C++，QML 等 NOTIFY/模型刷新
```

②的完整例子（表单类场景用）：

```cpp
Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
```

```qml
TextField {
    text: controller.name                 // C++ → QML：绑定显示
    onTextChanged: controller.name = text // QML → C++：写回（调 setName）
}
```

**注意**：这是“手工双向”——`setName()` 里必须自己 `emit nameChanged`，QML 的绑定才会刷新。
Qt 5.9 没有自动镜像式双向绑定（那是 Qt 6 的 `QProperty<T>` / `bindable`）。

**为什么 demo 20 选单向 + 动作接口**：状态所有权在 C++（单一数据源），QML 只发意图；
QML 直接写属性等于两个数据源，容易不一致。监控类工程建议保持 ①③；表单类才上 ②。

## 3. 方法（Q_INVOKABLE）：QML → C++ 的动作调用

```cpp
// C++ 侧：普通成员函数前加宏
Q_INVOKABLE void toggle(const QString& id);
```

```qml
// QML 侧：像调 JS 函数一样
onClicked: controller.toggle(model.id)
```

- 参数类型同样要 QML 认识（`QString/int/bool/QVariant` 最省心，别传裸结构体）；
- 同步执行：QML 调 `toggle` 会**卡在 GUI 线程**跑完才返回，重活（拉流、读盘）不能这么写——
  应改成 QML 调一个“发起”方法，C++ 后台做，做完发信号通知。

## 4. 信号：双向的通知

```cpp
// C++ 侧声明
signals:
    void activated(const QString& id, const QString& path);

// C++ 侧发射
emit activated(id, pathOfSelected());
```

QML 侧两种接收：

```qml
// ① 对象级 handler（信号名 → on+首字母大写）
Connections {
    target: controller
    onActivated: console.log(id, path)     // 信号参数直接变局部变量
}

// ② 属性里内联（对自身组件的信号才可）
onSomeSignal: { ... }
```

C++ 侧接收 QML 信号：把 QML 对象的信号 `connect` 到槽即可（与纯 C++ 完全一样）。

## 5. 元类型注册（本仓踩过的大坑，单独列）

Qt 5.9 只内置了一部分类型，**自定义类型和裸指针类型**必须注册，否则跨语言传参静默失败：

```cpp
// main() 里、任何 QML 引擎创建之前：
qRegisterMetaType<QAbstractItemModel*>("QAbstractItemModel*");   // 列表模型属性
qRegisterMetaType<MyStruct>("MyStruct");                          // 自定义值类型（需先 Q_DECLARE_METATYPE）
```

**症状对照**：

| 漏注册 | 现象 |
|---|---|
| `QAbstractItemModel*` 属性 | 窗口正常、列表**一行都没有**；stderr：`Unable to handle unregistered datatype` |
| 自定义类型用在信号参数 | 运行时 `QMetaObject::invokeMethod` 失败 / 传过去是 undefined |

## 6. 列表数据：QAbstractListModel（“很多行”的专用通道）

单值用属性，**成百上千行**必须用模型：

```cpp
class TreeModel : public QAbstractListModel {
    int rowCount(const QModelIndex&) const override;                 // 行数
    QVariant data(const QModelIndex&, int role) const override;      // 每行每列取值
    QHash<int, QByteArray> roleNames() const override;               // C++ 角色 → QML 名字
};
```

```qml
ListView {
    model: controller.model              // 整个模型给 ListView
    delegate: Text { text: model.label } // roleNames 决定 model.xxx
}
```

- 数据变更有三档：整表 `beginResetModel/endResetModel`（教学版）、
  单行 `dataChanged`、结构 `beginInsertRows/beginRemoveRows`（工程版，动画友好）；
- **拍平放 C++**（`TreeController::flattenInto`）：真机数据源自 SDK 回调，QML 只渲染。

## 7. 选型速查（拿到需求先查这张表）

| 需求 | 用 |
|---|---|
| 传一个对象给 QML（控制器/桥） | `setContextProperty` |
| 传一个值，且要随 C++ 变化自动刷新 | `Q_PROPERTY` + `NOTIFY` |
| QML 触发一个 C++ 动作 | `Q_INVOKABLE` |
| C++ 主动通知 QML“有事发生” | `signal` → `Connections` |
| 大量同构数据行 | `QAbstractListModel` + `ListView` |
| QML 里要 new 的组件 | `qmlRegisterType` |
| 全局唯一配置/主题 | `qmlRegisterSingletonType` |
| 只读枚举 | `qmlRegisterUncreatableType` |

## 8. 五条工程纪律（monitor-demo 的 QmlBridge 就是这么守的）

1. **对象所有权在 C++**：parent 交给 C++ 树，QML 不 delete、不 new C++ 对象；
2. **跨线程只用信号**：SDK 回调线程不碰 QML，`emit` 跨线程自动转 Queued；
3. **QML 只发意图**：`activate(id)` 这种“我想干嘛”，状态与结果由 C++ 算好再发回来；
4. **类型越简单越好**：跨语言参数用 `QString/int/bool/QVariant`，复杂数据走模型或 JSON 字符串；
5. **上下文注入在 setSource 前**，元类型注册在引擎创建前——两条顺序错了都是“静默空白”。

## 9. 最小完整例子（对照 demo 20）

```
C++: TreeController { Q_PROPERTY(model) + Q_INVOKABLE toggle/activate + signal activated/treeChanged }
       │ setContextProperty("controller")
QML: Tree.qml { ListView { model: controller.model } → 点击调 controller.toggle/activate }
       │ signal connect
C++: MainWindow { 面板显示 activated 内容；按钮反向调 expandAll/activate }
```

整套注册 + 属性 + 方法 + 信号 + 模型五种机制都在这一个 demo 里，改任何一个点都能直接看到效果。
整合步骤见 [docs/24-QML树接入C++整合步骤.md](24-QML树接入C++整合步骤.md)，命令见 [docs/23](23-常用命令速查.md)。

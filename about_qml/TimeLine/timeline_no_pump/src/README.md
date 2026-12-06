# 时间轴 · C++ QWidget 无动画泵版（15）

在 [14_timeline_cpp](../14_timeline_cpp/) 的基础上**去掉 16ms 动画泵**：

- 没有 `m_pump / m_lastTick / m_targetMsPerPx / m_anchor* / m_zooming`；
- 没有 `m_posShown` 平滑值，播放头直接用 `m_pos`；
- 滚轮/按钮/双击缩放**立即生效**；
- 拖动仍然是 1:1 跟手；拖动/定位仍 50ms 节流，缩放每次立即 force。

目的：对比“有补间”和“无补间”两种实现的复杂度与手感。坐标模型、交互、
绘制、信号都保持不变；按当前业务需要，**选区功能已移除**。

> 设计说明：`docs/18-时间轴-设计导读.md`（描述 14，补间部分在 15 中不存在）
> 业务流程：`docs/19-时间轴-业务流程与计算.md`（14 的流程，15 的缩放/播放头改为立即生效）
> 分步学习：`docs/20-时间轴-分步学习与实现.md`（按 Stage 一步步手搓）
> 原件：`demos/12_timeline_qml/Timeline.qml`

---

## 跑起来（CMake）

```bat
build.cmd          :: CMake + MinGW Makefiles，产物 build\timeline-no-pump-demo.exe
run.cmd
```

`build.cmd` 会自动找 cmake（PATH → `C:\Program Files\CMake` → Visual Studio 自带），
默认用 Qt 5.9.4 `mingw53_32` + MinGW 5.3；路径不同就先设环境变量：

```bat
set QT_ROOT=D:\SoftWare\Qt\5.9.4\mingw53_32
set MINGW_BIN=D:\SoftWare\Qt\Tools\mingw530_32\bin
build.cmd
```

支持 `build.cmd Debug`、`build.cmd clean`；`CMAKE_EXE` 也可以手动指定。

---

## 和 14 的行为差异

| 场景 | 14（有泵） | 15（无泵） |
|---|---|---|
| 滚轮缩放 | 每格 15% 指数补间 | **每格 15% 立即跳变** |
| 按钮缩放 | 0.6 倍补间 | 立即切 |
| 双击缩放 | 动画飞到目标 | 立即飞到目标 |
| 外部 `setPosition` | 指数平滑播放头 | **立即显示**，按外部频率跳步 |
| 点击/拖刻度 | 1:1 | 1:1（不变） |
| 拖动平移 | 1:1 | 1:1（不变） |
| 选区 | 支持（Shift 拖选、端点拖动） | **已移除（业务不需要）** |
| 悬停 | 不变 | 不变 |
| 缩放锚点 | 每帧按 anchor 反算 | 一次算完，仍保持锚点时刻不动 |
| 代码状态 | 当前值 + 目标值 + 锚点 | 只有当前值 |

demo 的播放定时器改成 50ms 一次，所以跳步更小；但它仍然是“直接 setPosition”，
不是补间，也不是动画泵。

---

## 为“跟手 + 基础要求”做的优化

- 拖动：绝对位移 + 3px 死区，切入平移时不再瞬间跳 3px；
- 播放：50ms 直接喂位置，缩小每次跳变的幅度；
- 绘制：缓存 10px 字体，paint 不再每帧构造 QFont；
- 中心：新增 `centerMs()` / `setCenterMs()`，可直接读/设中线时间；
- 缩放仍是一次算完，不引入任何补间。

---

## 操作

| 操作 | 效果 |
|---|---|
| 中线 | 固定在控件正中，标签显示中线处时刻；播放头正好在中线时变绿 |
| 左键拖动（>3px） | 平移：中线不动，刻度数字和录像段跟着动 |
| 滚轮 | 立即缩放（默认中线锚点，`setZoomAtCursor(true)` 改光标锚点） |
| Shift + 滚轮 | 左右平移 |
| 单击录像带 | 定位（拖动超过 3px 视为平移） |
| 悬停 | 十字线 + 气泡：时刻 / 录像类型 / 与播放头的差值 |
| 拖刻度带 | 拖播放头 / 连续定位 |
| 双击段落 | 缩放到该段前后 10%；空白处双击 = 全天 |
| `+` / `-` / `0` | 放大 / 缩小 / 全天 |

---

## 文件（一个控件一个 cpp）

```
timeline/                  可复用控件（不依赖 demo）
  TimelineTypes.h          录像段数据结构
  TimelineWidget.h         对外 API + 内部状态声明
  TimelineWidget.cpp       单文件，内部 5 区：
                           1 生命周期  2 数据/坐标  3 视窗/立即缩放
                           4 绘制      5 交互
                           分区只是阅读导航，不是多个 cpp

app/                       demo 业务（只调控件 API，不算坐标）
  main.cpp                 入口 + --shot 参数
  MainWindow.h/.cpp        窗口、工具栏、播放定时器、状态行、截图
  DemoData.h/.cpp          一天的假录像 + 时间文案

CMakeLists.txt             CMake 工程（qt5_wrap_cpp 显式 moc）
build.cmd / run.cmd        一键 CMake 构建 / 运行
```

一个 `TimelineWidget` 只对应 `TimelineWidget.cpp`；Data/View/Painter/Input 是逻辑分区，
文件头有 5 个 banner 用于跳转。

---

## 核心 API

| 调用 | 说明 |
|---|---|
| `setDomain(begin, end)` | 数据域（例如一整天） |
| `setSegments(list)` | 录像段，内部排序 + 合并 |
| `setPosition(ms)` | 播放位置，**立即生效** |
| `setView(begin, span)` | 直接设定视窗 |
| `centerMs()` / `setCenterMs(ms)` | 读/设中线时间（set 需控件有宽度） |
| `zoomIn/zoomOut/zoomToFit/zoomTo(b,e)` | 视图，立即生效 |
| `seekRequested` / `viewChanged` | 对外信号（拖动中 50ms 节流） |

---

## 适合 / 不适合

适合：

- 不需要缩放/播放头动画的场景；
- 想对比“有泵/无泵”复杂度；
- 外部播放位置本身就是高频率（例如 60Hz）输入。

不适合：

- 要求“滚轮缩放丝滑”“播放头连续移动”的场景；
- 希望慢速播放时播放头也平滑移动的场景。

---

## 截图

当前 DSH 沙箱里 Qt GUI 进程起不来（`QGuiApplication` 直接退出 `0xC0000020`），
所以本目录没有 `preview.png`。在正常桌面执行：

```bat
build\timeline-no-pump-demo.exe --shot preview.png
```

`--shot` 会离屏 `QWidget::render` 到 QPixmap，并模拟一次悬停，生成带气泡的截图。

编译状态：CMake + MinGW 5.3 + Qt 5.9.4 **已通过**（`build.cmd`，无警告）。
GUI 运行状态：本沙箱无法启动，需在真实桌面验收。

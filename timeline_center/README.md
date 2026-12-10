# 中点固定时间轴（21）

按“中点固定为基准”重写的回放时间轴 demo：C++ 自绘时间轴 + C++ 进度条 + QML 无背景图标按钮条（运行时 SVG 染色）。

## 功能清单

- 中线永远在控件正中，`centerMs` 是唯一基准；拖动改 `centerMs`，内容动、中线不动；
- 固定档位缩放：**24h / 12h / 6h / 2h / 1h / 12min**（滚轮、`<<`/`>>` 按钮、`+`/`-`/`0` 键）；
- 大刻度步长 = 跨度/12（24h→2h，12h→1h，6h→30min，2h→10min，1h→5min，12min→1min）；
- 刻度顶部对齐、长短在下；两个大刻度间 5 个小刻度，中间那个稍长；时间文字在刻度下方；
- 单击跳转（点击处时间移到中心，发 `seekRequested`）；拖动 3px 死区；
- 回放文件区间 3 色绘制（定时/移动侦测/告警），排序合并 + 二分可见裁剪；
- 亮色主题；无动画泵（拖动 1:1、缩放立即生效）；
- 回放/实时模式各一个**切换按钮**；单帧（40ms）、10s 前后跳；缩放调节；
- C++ `QProgressBar` 显示中心在可移动范围中的位置；
- QML 图标用 `image://icon` **运行时染色**，只保留一套单色 SVG 轮廓。

## 坐标模型

```text
P      = 当前档位跨度 / width
x(t)   = width/2 + (t - centerMs) / P
t(x)   = centerMs + (x - width/2) * P

center 合法范围：
  span <  domainSpan：center ∈ [begin + span/2, end - span/2]
  span >= domainSpan：center = domain 中点
```

## 档位与小刻度

| 档位 | 大刻度（span/12） | 小刻度（大刻度/6） |
|---|---|---|
| 24h | 2h | 20min |
| 12h | 1h | 10min |
| 6h | 30min | 5min |
| 2h | 10min | 100s |
| 1h | 5min | 50s |
| 12min | 1min | 10s |

刻度布局：顶部基线 `y=2`；大刻度到 `y=18`，中间小刻度到 `y=14`，其余到 `y=10`；标签 `y=20..34`；录像带 `y=40..58`；中心线从 `y=36` 开始。

## 操作

| 操作 | 效果 |
|---|---|
| 单击 | 点击处时间跳到中心（发 `seekRequested`） |
| 左键拖动（>3px） | 平移内容，中线不动 |
| 滚轮上/下 | 缩小/放大一档（24h ↔ 12min） |
| `<<` / `>>` 按钮 | 缩放档位，中间显示当前档位 |
| `+` / `-` / `0` | 放大 / 缩小 / 回 24h |
| 回放切换按钮 | 空闲=三角；回放中=双杆（蓝），1x 推进，到右端自动结束 |
| 实时切换按钮 | 空闲=圆底三角；实时中=圆底方框（蓝），每 250ms 跟随当前时间 |
| 单帧按钮 | ±40ms（25fps） |
| 10s 按钮 | ±10s |

## 时间轴 API

```cpp
void setDomain(qint64 begin, qint64 end);
void setSegments(const QVector<TimelineSegment>& segs);
void setCenterMs(qint64 ms);
qint64 centerMs() const;
void seekTo(qint64 ms);
void setZoomLevel(int level);   // 0..5
qint64 viewSpan() const;

signals:
    void centerChanged(qint64 centerMs);
    void zoomChanged(int level, qint64 spanMs);
    void seekRequested(qint64 centerMs);
```

## 文件地图

```
demos/21_timeline_center/
├─ timeline/                时间轴控件（一个类一个 cpp，不依赖 app/controls）
│  ├─ TimelineTypes.h       录像段结构 [begin,end)+kind
│  ├─ CenterTimeline.h      公开 API + 状态声明
│  └─ CenterTimeline.cpp    唯一实现：域/坐标 → 绘制 → 鼠标/滚轮/键盘
├─ app/                    demo 业务层（只调控件 API，不算坐标）
│  ├─ main.cpp              入口 + 高 DPI 属性 + --shot
│  ├─ MainWindow.h/.cpp     时间轴 + QProgressBar + 模式定时器，连控制区信号
│  └─ DemoData.h/.cpp       一天的假录像
├─ controls/               底部控制区（自包含，可整包复用）
│  ├─ PlaybackControlBar.h/.cpp  外壳：QQuickWidget + PlayerController + 注册 image://icon
│  ├─ PlayerController.h/.cpp    QML ↔ C++ 桥（mode/zoomText/timeText + 动作）
│  ├─ SvgIconProvider.h/.cpp     运行时 SVG 染色（6x 超采样 + AA + SourceIn）
│  ├─ qml.qrc               QML/SVG 资源
│  └─ qml/
│     ├─ PlayerBar.qml      按钮布局与动作
│     ├─ CtrlButton.qml     无背景图标按钮（image://icon 染色）
│     └─ icons/*.svg        10 个单色 SVG 轮廓
├─ CMakeLists.txt
├─ build.cmd / run.cmd
└─ README.md
```

### 依赖方向（单向，无环）

```text
app/MainWindow ──uses──▶ timeline/CenterTimeline
       │
       └──uses──▶ controls/PlaybackControlBar
                     ├─ PlayerController（QML 属性/方法）
                     ├─ QQuickWidget + qml.qrc ─▶ PlayerBar.qml ─▶ CtrlButton.qml
                     └─ SvgIconProvider ─▶ icons/*.svg
```

- `timeline/` 不知道 app、controls 存在；
- `controls/` 不知道 timeline、app 存在；
- `app/` 负责把两边接起来。

## 导读（按这个顺序看）

1. **先看状态**：`timeline/TimelineTypes.h` → `CenterTimeline.h`。记住两个真源：`centerMs`（时刻）+ `span`（档位跨度），像素坐标永远是算出来的，不存。
2. **再看绘制**：`CenterTimeline.cpp` 的 `drawRuler/drawSegments/drawCenterMark`。刻度公式 `step=span/12`、5 个小刻度 `step/6`，顶部对齐、标签在下；段用二分找可见起点。
3. **交互**：`mousePress/Move/Release` 的 3px 死区 + 绝对位移拖动；`wheelEvent` 按档位步进；点击走 `seekTo`。
4. **控制区桥**：`controls/PlayerController.h` —— `mode`（0 空闲/1 回放/2 实时）、`zoomText/timeText`、动作 `togglePlayback/toggleLive/frameBack…/zoomOut/zoomIn`，QML 只调这些，不碰时间轴。
5. **外壳与染色**：`PlaybackControlBar.cpp` 注册 `image://icon`；`SvgIconProvider.cpp` 把 `icon/<name>/<rrggbb>` 渲染成 pixmap；`CtrlButton.qml` 用 `iconName/iconActiveName` 换形状、`iconColor/iconActiveColor` 换颜色。
6. **业务接入**：`app/MainWindow.cpp` —— 连 `centerChanged/zoomChanged` 更新进度条与状态；连控制区 `modeChanged/stepRequested/zoomStepRequested` 驱动时间轴；250ms 定时器实现 1x 回放与实时跟随。
7. **构建**：`CMakeLists.txt` 的 `qt5_wrap_cpp` + `CMAKE_AUTORCC` + Qt5 的 `Widgets/Quick/QuickWidgets/Svg`。

## 关键机制速记

- **中点固定**：`x = W/2` 永远对应 `centerMs`，缩放/拖动只改 `centerMs`，中线不动；
- **跟手**：拖动用 `pressCenter - dx*P`（绝对位移），只用 `update()`，信号 50ms 节流、松手补发；
- **档位缩放**：只切换 `span`，`centerMs` 尽量不变，贴边时 clamp；
- **模式切换**：回放/实时各一个按钮；`onModeChanged` 停旧定时器再按模式启动；
- **进度条语义**：`(center - minCenter) / (maxCenter - minCenter)`，即“中心在可移动范围的位置”，不是当天百分比；
- **图标染色**：一套 SVG 轮廓 + `QSvgRenderer` 6x 超采样 + 抗锯齿 + `SourceIn` 蒙版刷色，颜色/形状都是运行时参数。

## 已知限制（诚实说明）

- 实时模式数据域固定为“当天 00:00–24:00”，跨天/历史缓存增量加载只做了方案分析，未落代码；
- 进度条是“中心位置”，不是当天百分比，也不是文件播放进度；
- 单帧 40ms 在 6h 视图下视觉几乎不动（只有毫秒读数变化），缩到 12min 档才明显；
- “缩放调节”是时间轴档位，不是播放倍率；
- GUI 与图标清晰度需在真实桌面验收（本沙箱无法启动 Qt 窗口）。

## 跑起来

需要 Qt 5.9 自带的 `Quick / QuickWidgets / Svg` 模块：

```bat
build.cmd
run.cmd
```

产物：`build\timeline-center-demo.exe`；截图：`build\timeline-center-demo.exe --shot preview.png`。

CMake + MinGW 5.3 + Qt 5.9.4 构建通过；`qmllint` 通过。

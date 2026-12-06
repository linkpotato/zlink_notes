# 18 · 布局 + 容器 + 标题栏 + 视频区 + 悬停按钮

一个**能直接看懂的完整例子**：监控 1/2/4 分屏，鼠标移进画面 → 右上角浮出「关闭」→ 该格变空闲 → 点「打开」恢复。

比 [17_monitor_hover_widgets](../17_monitor_hover_widgets/) 少了三样“专题内容”，所以更适合先读：

| 18 没有 | 17 有 |
|---|---|
| 模拟 SDK 子类化吞消息（`SetWindowLongPtr` + `wndProc`） | ✅ 有，用来证明“被接管后悬浮条还能用” |
| 通道列表、状态栏提示、抓图/放大按钮 | ✅ 有 |
| 扫描线、时钟、LIVE 角标 | ✅ 有（18 只画纯色占位） |

**16:9 留黑两边都有**，18 里也完整保留（见要点 4）——2 路分屏时上下留黑最明显。

## 跑起来

```bat
cd demos\18_layout_container
build.cmd          :: CMake + MinGW → build\layout-container-demo.exe
run.cmd
```

## 结构：三层，各管一件事

```
MainWindow                                  1/2/4 分屏 + 命中判定
└─ MonitorTile        QWidget ★原生         标题栏 + 内容区的组合
   ├─ MonitorTitleBar QWidget               26px，自绘（点/名字/编号/分割线）
   └─ MonitorContent  QWidget               内容容器
      ├─ VideoWindow  QWidget ★原生          视频区（真机上是 SDK 的 HWND）
      ├─ QLabel                                空闲占位（关闭后显示）
      └─ HoverBar     QWidget ★原生           悬浮按钮条（关闭 / 打开）
```

> 为什么 `MonitorTile` 也要原生：里面装着两个原生子窗口。格子不是原生窗的话，
> 子窗口会被挂到"最近的"原生祖先（顶层窗口）上，切分屏时格子移动/缩放、它们不跟手。
> 见要点 7。

| 文件 | 一句话 |
|---|---|
| [MonitorTitleBar.cpp](MonitorTitleBar.cpp) | 标题栏自绘，`setFixedHeight(26)`，**不知道内容区存在** |
| [MonitorContent.cpp](MonitorContent.cpp) | 内容区容器，**不知道标题栏存在**；管视频/占位/悬浮条的显隐时序 |
| [MonitorTile.cpp](MonitorTile.cpp) | `QVBoxLayout` 把两者拼起来；把内容区的信号往上报 |
| [VideoWindow.cpp](VideoWindow.cpp) | 原生视频窗，只画占位 |
| [HoverBar.cpp](HoverBar.cpp) | 原生悬浮条，两个按钮 |
| [HoverWatcher.cpp](HoverWatcher.cpp) | 进程级消息过滤 + 200ms 轮询，只喊“光标动了” |
| [MainWindow.cpp](MainWindow.cpp) | 1/2/4 布局切换 + 用几何判定命中 |

## 要点 1：两段式布局

```cpp
// MonitorTile.cpp
QVBoxLayout* lay = new QVBoxLayout(this);
lay->setContentsMargins(1, 1, 1, 1);   // 留 1px 给外框
lay->setSpacing(0);
lay->addWidget(m_title);               // 高度由 setFixedHeight(26) 决定
lay->addWidget(m_content, 1);          // stretch = 1，吃掉剩余
```

内容区**不用算 y 偏移**——它被摆在标题栏下面，自己的 `(0,0)` 就是内容区左上角。标题栏以后改高度，内容区一行不用改。

## 要点 2：名额池，切分屏不重建控件

```cpp
while (QLayoutItem* item = m_grid->takeAt(0))
    delete item;                       // 只删布局项，不删控件
for (MonitorTile* t : m_tiles) { t->hide(); t->setHovered(false); }
if (m_split == 1)      m_grid->addWidget(m_tiles[m_active], 0, 0);
else if (m_split == 2) for (i<2) m_grid->addWidget(m_tiles[i], 0, i);
else                   for (i<4) m_grid->addWidget(m_tiles[i], i/2, i%2);
```

`QWidgetItem` 析构不删 widget，所以 `delete item` 安全；写成 `delete item->widget()` 就把格子删了。
真机上视频窗是原生 HWND，销毁重建 = 句柄变了 = SDK 断流。

## 要点 3：stretch 每轮重设

```cpp
m_grid->setColumnStretch(1, m_split == 1 ? 0 : 1);
m_grid->setRowStretch(1,    m_split == 4 ? 1 : 0);
```

不设 → 格子按 sizeHint 挤在左上角；不重置 → 从 1 路切回 4 路时列宽变歪。

## 要点 4：16:9 摆位（2 路分屏时最明显）

```cpp
// MonitorContent.cpp
QRect MonitorContent::videoRect() const {
    const QRect area = rect();
    const double aspect = 16.0 / 9.0;
    int w = area.width();
    int h = int(w / aspect);          // ① 先按宽试探
    if (h > area.height()) {          // ② 超高就按高反推宽
        h = area.height();
        w = int(h * aspect);
    }
    return QRect(area.x() + (area.width() - w) / 2,     // ③ 居中，多余留黑
                 area.y() + (area.height() - h) / 2, w, h);
}
```

| 分屏 | 格子大致比例 | 结果 |
|---|---|---|
| **2 路** | 宽而高（≈500×590） | 画面按宽算只有 ≈500×281，**上下大块留黑** |
| 4 路 | ≈500×300 | 接近 16:9，几乎铺满 |
| 1 路 | 很宽 | 按高反推，**左右留黑** |

三个细节：

- **悬浮条跟着画面走**：`barRect()` 以 `videoRect()` 的右上角为基准，留黑时按钮压在画面上，不会飘到黑边里；
- **留黑区也画了一层底色 + 一圈外框**（`MonitorContent::paintEvent`），这样“哪块是 16:9 的画面区”一眼能看出来；这条线在原生视频窗之外，不会被盖住；
- **命中判定仍用整块内容区**（`hoverRectGlobal()` 返回 `rect()`）：鼠标落在黑边上也算进入这一路，符合监控软件的手感。

## 要点 5：视频是原生窗，所以不能用 enterEvent

`VideoWindow` 设了 `WA_NativeWindow`，鼠标移进去时消息进的是**它自己的** wndproc，内容区/格子收不到 `enterEvent`。
所以检测放到外面：

```cpp
// HoverWatcher：进程级消息过滤，WM_MOUSEMOVE 在 DispatchMessage 之前就能拿到
qApp->installNativeEventFilter(this);
// 再叠 200ms 的 QCursor::pos() 轮询兜底
```

命中判定不碰事件，只比几何：

```cpp
// MainWindow.cpp
const bool inside = t->contentHoverRect().contains(pos);   // 屏幕坐标
t->setHovered(inside);
```

## 要点 6：悬浮条也必须是原生窗

视频是原生子窗口，Qt 画的普通控件会被它整块盖住（背层位图在原生子窗口下面）。所以：

```cpp
// HoverBar.cpp
setAttribute(Qt::WA_NativeWindow);     // 自己也是原生窗
...
// MonitorContent.cpp
m_bar->show();
m_bar->raise();                        // SetWindowPos(HWND_TOP)，压到视频之上
```

显示/隐藏各带延迟（120ms / 320ms）：快速划过的鼠标不弹条，从画面挪到按钮上不闪。

## 要点 7：原生子窗口的“宿主链”必须连续

`VideoWindow` / `HoverBar` 都是原生窗，它们真正的父 HWND 是**最近的**有 HWND 的祖先。所以格子自己也设了 `WA_NativeWindow`：

```cpp
// MonitorTile.cpp
setAttribute(Qt::WA_NativeWindow);   // 格子原生 → 子窗口挂在格子上，格子在动它们就动
```

不设会怎样：子窗口被挂到顶层窗口上，变成整个客户区的兄弟窗口。

- 4 路时位置刚好对（格子本来就在那个位置）；
- **切到 2 路**：格子重新布局，子窗口不跟手 → 视频占位停在旧位置/宽度还是老尺寸，甚至盖住别的格子；
- 内层 `HoverBar` 的 `raise()` 也失去意义（它和视频不在同一个父 HWND 下了）。

## 想继续往下加

| 想加的东西 | 去哪看 |
|---|---|
| 模拟 SDK 接管画面窗口（子类化 wndproc 吞消息） | [17 的 VideoWindow](../17_monitor_hover_widgets/VideoWindow.cpp) |
| 通道列表、状态栏提示、抓图/放大 | [17 的 MainWindow](../17_monitor_hover_widgets/MainWindow.cpp) |
| 扫描线、时钟、LIVE 角标 | [17 的 VideoWindow](../17_monitor_hover_widgets/VideoWindow.cpp) |
| 关闭后能在列表里恢复 | 17 的 `ChannelInfo` + `applyChannels()` |

三个 demo 的关系：**16 = QML 视觉参考，17 = 完整对接版，18 = 去掉专题内容的完整例子**。

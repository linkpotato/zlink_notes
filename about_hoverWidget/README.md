# 18 · 布局 + 容器 + 标题栏 + 视频区 + 悬停按钮

一个**能直接看懂的完整例子**：监控 1/2/4 分屏，鼠标移进画面 → 右上角浮出「关闭」→ 该格变空闲 → 点「打开」恢复。
画面由内置的 **SDK 代理模拟器**用 GDI 直绘（子类化 HWND + 吞鼠标），不是 Qt 画的。

比 [17_monitor_hover_widgets](../17_monitor_hover_widgets/) 少了三样“专题内容”，所以更适合先读：

| 18 没有 | 17 有 |
|---|---|
| 通道列表、状态栏提示、抓图/放大按钮 | ✅ 有 |
| 扫描线、时钟、LIVE 角标 | ✅ 有（18 的画面由代理 GDI 直绘） |

**SDK 接管两边都有**：18 是**真实代理模拟器**（子类化 wndproc + GDI 直绘 + 吞鼠标，见下文“真实的 HWND 代理场景”），
17 是“纯吞消息”的开关。**16:9 留黑两边也都保留**（见要点 4）——2 路分屏时上下留黑最明显。

## 跑起来

```bat
cd demos\18_layout_container
build.cmd          :: CMake + MinGW → build\layout-container-demo.exe
run.cmd
```

## 结构：三层，各管一件事

```
MainWindow                                  1/2/4 分屏 + 命中判定 + 代理接线
└─ MonitorTile        QWidget ★原生         标题栏 + 内容区的组合
   ├─ MonitorTitleBar QWidget               26px，自绘（点/名字/编号/分割线）
   └─ MonitorContent  QWidget               内容容器
      ├─ VideoWindow  QWidget ★原生          最小宿主：有 HWND、不画、交给代理
      ├─ QLabel                                空闲占位（关闭后显示）
      └─ HoverBar     QWidget ★原生           悬浮按钮条（关闭 / 打开）
HoverWatcher         QObject (app)         进程消息 + 轮询，喊“光标动了”
SdkPlayer            抽象接口 (app)         视频渲染来源：startPlay / stopPlay / stopAll
SdkProxyMock         QObject (test)        接口的模拟实现：接管 4 个 HWND，GDI 直绘 + 吞鼠标
```

> 为什么 `MonitorTile` 也要原生：里面装着两个原生子窗口。格子不是原生窗的话，
> 子窗口会被挂到"最近的"原生祖先（顶层窗口）上，切分屏时格子移动/缩放、它们不跟手。
> 见要点 7。

| 文件 | 一句话 |
|---|---|
| [MonitorTitleBar.cpp](app/MonitorTitleBar.cpp) | 标题栏自绘，`setFixedHeight(26)`，**不知道内容区存在** |
| [MonitorContent.cpp](app/MonitorContent.cpp) | 内容区容器，**不知道标题栏存在**；管视频/占位/悬浮条的显隐时序 |
| [MonitorTile.cpp](app/MonitorTile.cpp) | `QVBoxLayout` 把两者拼起来；把内容区的信号往上报 |
| [VideoWindow.cpp](app/VideoWindow.cpp) | 最小宿主：有 HWND、Qt 不覆盖、系统不擦背景；未接代理时只画占位提示 |
| [HoverBar.cpp](app/HoverBar.cpp) | 原生悬浮条，两个按钮 |
| [HoverWatcher.cpp](app/HoverWatcher.cpp) | 进程级消息过滤 + 200ms 轮询，只喊“光标动了” |
| [test/SdkProxyMock.cpp](test/SdkProxyMock.cpp) | 真实代理模拟：子类化 wndproc + 吞鼠标 + GDI 直绘推帧 |
| [MainWindow.cpp](app/MainWindow.cpp) | 1/2/4 布局切换 + 几何命中 + 把 4 个 HWND 交给代理 |

## 接口速查（要抄哪一段，照着表拿）

| 类 | 对外接口 | 用途 |
|---|---|---|
| `VideoWindow` | `WId hwnd()` · `setChannel()` · `setProxied()` | 交给 SDK 的最小宿主 |
| `MonitorTile` | `setChannel / setActive / setOpen / setHovered / contentHoverRect / videoHwnd / setProxied` | 上层操作一个格子 |
| `HoverWatcher` | `start()` / `stop()` + 信号 `cursorMoved(pos)` | 悬浮检测 |
| `SdkPlayer`（app 接口） | `startPlay(hwnd,ch)` / `stopPlay(hwnd)` / `stopAll()` / `statusText()` | 产品代码唯一依赖 |
| `SdkProxyMock`（test 实现） | 实现 SdkPlayer；另暴露 `attach/detach/stats()` 供调试 | 模拟 SDK（真机换成 SdkRealPlayer） |

真实 SDK 的对接案例写在**入口 [main.cpp](main.cpp)** 顶部注释里：拿句柄 → `realplay(hwnd)` → 关流 `stop(handle)`，四条硬性约束一并列出。

## 要点 1：两段式布局

```cpp
// MonitorTile.cpp
QVBoxLayout* lay = new QVBoxLayout(this);
lay->setContentsMargins(1, 1, 1, 1);   // 留 1px 给外框
lay->setSpacing(0);
lay->addWidget(m_titleBar);               // 高度由 setFixedHeight(26) 决定
lay->addWidget(m_contentArea, 1);          // stretch = 1，吃掉剩余
```

内容区**不用算 y 偏移**——它被摆在标题栏下面，自己的 `(0,0)` 就是内容区左上角。标题栏以后改高度，内容区一行不用改。

## 要点 2：名额池，切分屏不重建控件

```cpp
while (QLayoutItem* item = m_gridLayout->takeAt(0))
    delete item;                       // 只删布局项，不删控件
for (MonitorTile* t : m_tiles) { t->hide(); t->setHovered(false); }
if (m_split == 1)      m_gridLayout->addWidget(m_tiles[m_activeSlot], 0, 0);
else if (m_split == 2) for (i<2) m_gridLayout->addWidget(m_tiles[i], 0, i);
else                   for (i<4) m_gridLayout->addWidget(m_tiles[i], i/2, i%2);
```

`QWidgetItem` 析构不删 widget，所以 `delete item` 安全；写成 `delete item->widget()` 就把格子删了。
真机上视频窗是原生 HWND，销毁重建 = 句柄变了 = SDK 断流。

## 要点 3：stretch 每轮重设

```cpp
m_gridLayout->setColumnStretch(1, m_split == 1 ? 0 : 1);
m_gridLayout->setRowStretch(1,    m_split == 4 ? 1 : 0);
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
m_hoverBar->show();
m_hoverBar->raise();                        // SetWindowPos(HWND_TOP)，压到视频之上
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

## 要点 8：真实的 HWND 代理场景（为什么“裸 QWidget”不行）

实测结论：**裸 QWidget 接不了 SDK 代理** —— 不是差在类名，而是差在它没有 HWND。
Qt 里只有设了 `WA_NativeWindow`（或调用过 `winId()`）的控件才是真窗口；裸 QWidget 是 alien
控件，只是父窗口 backing store 里的一块“图层”。SDK 代理要 `SetWindowLongPtr(GWLP_WNDPROC)`
+ GDI 直绘，没有 HWND 就无处可挂 → “代理没发生、内容也不显示”。

`VideoWindow` 就是**裸 QWidget + 最小契约**（[VideoWindow.cpp](app/VideoWindow.cpp)）：

```cpp
setAttribute(Qt::WA_NativeWindow);        // ① 有 HWND（代理的挂载点）
setAttribute(Qt::WA_PaintOnScreen);       // ② Qt 双缓冲别覆盖代理画的帧
setAttribute(Qt::WA_NoSystemBackground);  // ③ 系统/Qt 别擦背景
setAttribute(Qt::WA_OpaquePaintEvent);
setAutoFillBackground(false);
// paintEvent 留空：画面 100% 归代理；只在“未接代理”时画占位提示
```

`SdkProxyMock`（[test/SdkProxyMock.cpp](test/SdkProxyMock.cpp)，**test 层**）实现了 [app/SdkPlayer.h](app/SdkPlayer.h) 这个接口，模拟真实 SDK 的三件事，**以单个子窗口 HWND 为最小接管单元**：

```cpp
// app/SdkPlayer.h —— 产品代码只依赖这个接口，test 层才是模拟实现
virtual bool startPlay(WId hwnd, const QString& channel) = 0;   // 真机 = realplay(hwnd)
virtual bool stopPlay(WId hwnd) = 0;                            // 真机 = stop(handle)
virtual void stopAll() = 0;
virtual QString statusText() const = 0;
```

1. **子类化**：`SetWindowLongPtrW(hwnd, GWLP_WNDPROC, proxyWndProc)`；
2. **吞鼠标**：鼠标消息一律 `return 0`（这就是“被接管后 Qt 收不到鼠标”）；
3. **GDI 直绘推帧**：60ms 一次，`GetDC` + `FillRect`/`DrawText` 直接往 HWND 画，
   完全不走 Qt 绘制 —— 顶栏勾掉「SDK 代理」后画面只剩“未接代理”占位，就是证据。

HWND 的对外接口只有一个，逐层暴露：

```cpp
WId VideoWindow::hwnd() const { return winId(); }      // 本类唯一对外接口
WId MonitorContent::videoHwnd() const { ... }          // 内容区转发
WId MonitorTile::videoHwnd() const { ... }             // 格子转发 → MainWindow 逐路 startPlay
```

### 验证步骤

1. 启动（代理默认开）：4 格都有画面，是代理画的（有移动扫描条、帧号在涨）；
2. **晃一下鼠标**：顶栏“吞鼠标 N 条”在涨 → 视频窗的消息确实被代理吃掉了；
3. **移进画面**：悬浮「关闭」照样出现 —— 因为检测走的是进程消息过滤 + 几何，不碰被吞的窗口；
4. 点「关闭」：格子变空闲，该路 HWND 还在代理手里（隐藏窗口不推帧）；再「打开」继续有画面；
5. 勾掉「SDK 代理」：逐路还原 wndproc、停推帧，画面变“未接代理”占位 —— 证明画面 100% 是代理的；
6. 换成**自己的真 SDK**：仿照 `test/SdkProxyMock` 写一个 `SdkRealPlayer`
   （实现 `app/SdkPlayer.h` 的四个纯虚函数），在 [main.cpp](main.cpp) 里把 new 的对象换掉，
   app 层一行不动。

## 要点 9：为什么没有 Qt 的多媒体绘制 —— 和 Qt 机制的因果关系

这个 demo 里 **Qt 一行媒体绘制代码都没有**，这不是省略，是架构决定的。四个机制依次保证：

```
Qt 绘制模型          效果
─────────────────────────────────────────────────────────────
backing store       整棵控件树画进一张离屏位图，再 blit 到顶层窗口
                     → 普通控件是"位图里的图层"，SDK 无法在图层上渲染
WA_NativeWindow     该控件单独开一个 HWND，在 backing store 里"挖一个洞"
                     → 洞里的像素不归 Qt 管，谁拥有 HWND 谁画
WA_PaintOnScreen    Qt 不给这个控件开双缓冲
                     → Qt 的 backing store 永远不会回刷这个窗口
WA_NoSystemBackground 系统/Qt 不擦背景
paintEvent 留空       Qt 在这个洞上不产生任何像素
```

于是媒体帧的**整个生命周期都不经过 Qt**：

```
SDK：解码 → 渲染 → GetDC/GDI 或 DirectDraw 直接写 HWND 像素
Qt ：只当"窗口管理员"——创建 HWND、摆位置（16:9 setGeometry）、
     显隐（关闭一路）、z 序（浮层压在上面）
```

这直接推出三条“为什么”：

1. **为什么普通 Qt 控件画不到视频上面** → 视频不是位图里的图层，是独立的 HWND；
   backing store 永远在它下面 → 浮层（`HoverBar`）自己也得是原生窗；
2. **为什么视频窗的鼠标事件会丢** → 鼠标消息进的是那个 HWND 的 wndproc，
   而它被 SDK 换掉了 → 悬浮检测必须外置（进程消息 + 几何）；
3. **为什么缩放是 Qt 的事、画面是 SDK 的事** → Qt 只改洞的大小（`setGeometry`），
   SDK 自己 `GetClientRect` 拿新尺寸重采样渲染，两边不打架。

一句话：**Qt 不产生、不搬运、不合成任何媒体帧；它只负责“洞”的几何与可见性。**
这也是为什么真机对接时 `VideoWindow::paintEvent` 必须留空——任何 Qt 绘制都是在
和 SDK 抢同一个 HWND 的像素，结果就是黑屏、白闪或撕裂。

## 想继续往下加

| 想加的东西 | 去哪看 |
|---|---|
| 模拟 SDK 接管画面窗口（子类化 wndproc 吞消息） | [17 的 VideoWindow](../17_monitor_hover_widgets/VideoWindow.cpp) |
| 通道列表、状态栏提示、抓图/放大 | [17 的 MainWindow](../17_monitor_hover_widgets/MainWindow.cpp) |
| 扫描线、时钟、LIVE 角标 | [17 的 VideoWindow](../17_monitor_hover_widgets/VideoWindow.cpp) |
| 关闭后能在列表里恢复 | 17 的 `ChannelInfo` + `applyChannels()` |

三个 demo 的关系：**16 = QML 视觉参考，17 = 完整对接版，18 = 去掉专题内容的完整例子**。

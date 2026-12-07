#include <QApplication>

#include "MainWindow.h"
#include "SdkProxyMock.h"

// =====================================================================
// 【结构关系注释】—— 全工程的类结构 / 所有权 / HWND 关系 / 生命周期
// =====================================================================
//
// ── 1. 分层与组装（谁 new 谁，谁注入谁）──────────────────────────
//
//   main.cpp（组装层）
//     ├─ new SdkProxyMock      栈上对象，先建后死（生命周期比窗口长）
//     └─ MainWindow w(&player) 构造注入 SdkPlayer*（MainWindow 不拥有它）
//
//   app/（产品层，只依赖 SdkPlayer 接口，不 include test/）
//     MainWindow ─拥有─▶ MonitorTile ×4（名额池，只改 geometry 不 reparent）
//                       └─ MonitorTitleBar（26px 自绘标题栏）
//                       └─ MonitorContent ─拥有─▶ VideoWindow（原生宿主）
//                                              └─ QLabel 空闲占位
//                                              └─ HoverBar（原生悬浮条）
//     MainWindow ─使用─▶ HoverWatcher（进程消息过滤 + 200ms 轮询）
//     MainWindow ─调用─▶ SdkPlayer（抽象接口：startPlay/stopPlay/stopAll）
//
//   test/（测试层，接口的模拟实现）
//     SdkProxyMock : QObject, SdkPlayer
//       子类化 wndproc + 吞鼠标 + GDI 直绘推帧
//       真机 = 仿照它写 SdkRealPlayer，main.cpp 换 new 的对象
//
// ── 2. HWND 关系（Qt 控件树 ≠ Windows 窗口树）───────────────────
//
//   MainWindow(HWND)
//     └─ MonitorTile(HWND) ★原生
//         ├─ VideoWindow(HWND)  z=底  ← 交给 SDK 的唯一句柄
//         └─ HoverBar(HWND)     z=顶  ← show() + raise() 压住视频
//
//   规则：
//   · 格子必须原生（WA_NativeWindow），否则子 HWND 挂到顶层窗口、
//     切分屏时位置不跟手（二通道跑位 bug 的根因）；
//   · 视频窗最小契约 = WA_NativeWindow + WA_PaintOnScreen +
//     WA_NoSystemBackground + 空 paintEvent（画面 100% 归 SDK）；
//   · 只改 geometry，绝不 reparent / setWindowFlags / QSS 背景透明。
//
// ── 3. HWND 可靠获取（绑定前校验，约定）──────────────────────────
//
//   时机：show() → 布局完成（真实几何）→ videoHwnd() → 校验 → realplay
//   校验（任一不过就不绑，显示占位 + 重试）：
//     IsWindow(h)         句柄活着
//     GetClientRect > 0   有真实尺寸
//     IsWindowVisible(h)  已显示
//     真机再加：GetParent(h) 仍是预期格子 / wndproc 未被接管
//
// ── 4. 生命周期顺序（顺序错了就是崩溃/断流）───────────────────────
//
//   开一路：  show → 布局 → videoHwnd() 校验 → startPlay(hwnd, channel)
//   关一路：  stopPlay(handle) → hide          （UI 侧用 singleShot(0) 延迟改窗）
//   退出：    stopAll() → 摘 HoverWatcher 过滤器 → 析构窗口
//             （~MainWindow / closeEvent 第一行，先于任何子控件销毁）
//
// ── 5. 所有权规则 ──────────────────────────────────────────────
//
//   · 窗口对象归 Qt 父对象树（parent 构造），谁 parent 谁负责销毁；
//   · SdkPlayer 指针由组装层持有并保证生命周期（MainWindow 不拥有、不 delete）；
//   · 4 个格子一次建好永久复用，切 1/2/4 只 takeAt/addWidget/show-hide。
//
// =====================================================================
// 入口案例：真实 SDK 对接（把 test 层的 SdkProxyMock 换成你的实现）
//
//   仿照 test/SdkProxyMock 写 SdkRealPlayer（实现 app/SdkPlayer.h 的
//   纯虚函数），把下面 new 的对象换掉即可，app 层一行不动：
//
//      startPlay → sdk.realplay(reinterpret_cast<HWND>(hwnd))
//      stopPlay  → sdk.stop(handle)
//
//   硬性约束：
//     1. 视频窗必须原生 + WA_PaintOnScreen，paintEvent 留空；
//     2. 只改 geometry，绝不 reparent（HWND 重建 = 句柄作废）；
//     3. 关闭一路：先 stopPlay 再隐藏窗口；
//     4. 退出前先 stopAll，再销毁窗口。
// =====================================================================

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("layout-container-demo"));

    SdkProxyMock player;              // 测试实现；真机换成 SdkRealPlayer
    MainWindow w(&player);
    w.show();

    return app.exec();
}

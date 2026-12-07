#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QPoint>
#include <QTimer>

// 悬浮检测：**不挂在任何控件上**。
//
// 为什么不能直接在视频窗口上判断鼠标进入：
//   VideoWindow 是原生子窗口，鼠标移进去时消息进的是它自己的 wndproc，
//   父控件（内容区/格子）根本收不到 enterEvent；真机上 SDK 还会把它的
//   窗口过程换掉，连它自己的 Qt 事件都没了。
//
// 所以这里走两条通道：
//   1) 进程级原生消息过滤：WM_MOUSEMOVE 在 Qt 消息泵 DispatchMessage 之前就能拿到；
//   2) 200ms 轮询 QCursor::pos()：消息到不了进程时（跨进程窗口等）兜底。
class HoverWatcher : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit HoverWatcher(QObject* parent = nullptr);

    // ── 对外接口 ────────────────────────────────────────────
    void start();   // 装全局过滤器 + 开轮询
    void stop();    // 摘过滤器 + 停轮询（销毁前必须调用）
    // QCoreApplication 不会自动移除已销毁的过滤器对象，不摘就是悬空指针。

signals:
    void cursorMoved(const QPoint& globalPos);

protected:
    bool nativeEventFilter(const QByteArray& eventType, void* message, long* result) override;

private:
    QTimer m_pollTimer;
};

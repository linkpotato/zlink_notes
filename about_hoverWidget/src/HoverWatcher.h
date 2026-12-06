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

    void start();

signals:
    void cursorMoved(const QPoint& globalPos);

protected:
    bool nativeEventFilter(const QByteArray& eventType, void* message, long* result) override;

private:
    QTimer m_poll;
};

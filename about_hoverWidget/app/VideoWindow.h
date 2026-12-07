#pragma once

#include <QString>
#include <QWidget>

// “SDK 宿主窗口”的最小契约 —— 一个 QWidget 能被 SDK 代理接管的全部条件：
//
//   1. WA_NativeWindow         必须有独立 HWND。
//                              裸 QWidget 是 alien 控件，没有 HWND，
//                              SDK 代理（子类化 wndproc + GDI 直绘）无处可挂，
//                              表现就是“代理没发生、内容也不显示”。
//                              （Qt 里只有调过 winId() / 设了该属性的控件才有 HWND）
//   2. WA_PaintOnScreen        不让 Qt 的双缓冲覆盖画面：
//                              Qt 的 backing store 会 BitBlt 冲掉代理画的帧。
//   3. WA_NoSystemBackground
//      + WA_OpaquePaintEvent
//      + setAutoFillBackground(false)
//                              不让系统 / Qt 擦背景（否则每帧先刷白再画）。
//   4. paintEvent 留空          画面 100% 归代理；这里只在“未接代理”时画占位提示。
//
// 真机对接：把 winId() 交给 SDK 的 realplay(hwnd) 即可，其余什么都不用改。
class VideoWindow : public QWidget {
    Q_OBJECT
public:
    explicit VideoWindow(QWidget* parent = nullptr);

    // ── 对外接口：SDK 对接只需要这三样 ───────────────────────
    //  1) hwnd()       拿到窗口句柄交给 realplay(hwnd)
    //  2) setChannel() 通道标识（标题栏 / 代理文案用）
    //  3) setProxied() 通知"代理已接管"（接管后本类不再画占位）
    WId hwnd() const { return winId(); }
    void setChannel(const QString& id, const QString& name);
    void setProxied(bool on);
    bool proxied() const { return m_proxied; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_channelId = QStringLiteral("CH--");
    QString m_channelName = QStringLiteral("未命名通道");
    bool m_proxied = false;
};

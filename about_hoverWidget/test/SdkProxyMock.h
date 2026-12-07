#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QWidget>

#include "SdkPlayer.h"

// 【测试层】SdkPlayer 的模拟实现 —— 模拟真实监控 SDK 拿窗口句柄后的行为：
//   1. 子类化目标 HWND 的窗口过程（GWLP_WNDPROC）；
//   2. 吞掉全部鼠标消息；
//   3. 用自己的定时器直接往 HWND 里 GDI 直绘推帧（不走 Qt 绘制）。
//
// 产品代码（app/）只依赖 SdkPlayer 接口；真机写一个 SdkRealPlayer 实现
// 同一接口替换这里即可，app 层一行不用动。
//
// 以【单个子窗口 HWND】为最小接管单元，每路一个独立会话（真机 = 每路一次 realplay/stop）。
class SdkProxyMock : public QObject, public SdkPlayer {
    Q_OBJECT
public:
    explicit SdkProxyMock(QObject* parent = nullptr);
    ~SdkProxyMock() override;

    // ── SdkPlayer 接口 ─────────────────────────────────────
    bool startPlay(WId hwnd, const QString& channel) override;
    bool stopPlay(WId hwnd) override;
    void stopAll() override;
    QString statusText() const override;

    // ── 低层操作（示例/调试用，产品代码不直接调用）──────────
    bool attach(WId hwnd, const QString& channelText);
    bool detach(WId hwnd);
    void detachAll();
    bool attached(WId hwnd) const;

    struct Stats {
        int attached = 0;   // 接管中的路数
        int frames = 0;     // 累计推帧数
        int eaten = 0;      // 累计吞掉的鼠标消息
    };
    Stats stats() const;

private:
    void tick();

    struct Session {
        quintptr hwnd = 0;
        quintptr oldProc = 0;
        QString text;
        int frame = 0;
    };

    QHash<quintptr, Session> m_sessions;   // 键 = HWND，每路一个独立会话
    QTimer m_renderTimer;
    int m_eaten = 0;
};

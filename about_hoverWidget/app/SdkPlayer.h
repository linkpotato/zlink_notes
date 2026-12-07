#pragma once

#include <QString>
#include <QWidget>

// 视频渲染来源的抽象接口：产品代码（MainWindow）只认它，不认任何具体 SDK。
//
//   真机：写一个 SdkRealPlayer 包装厂商 DLL
//         startPlay → sdk.realplay(reinterpret_cast<HWND>(hwnd))
//         stopPlay  → sdk.stop(handle)
//   测试：test/SdkProxyMock 模拟（子类化 wndproc + 吞鼠标 + GDI 直绘）
//
// 所有"接管"类依赖都从这里走，产品层永远不会 include 测试层。
// 完整的结构关系（分层/所有权/HWND/生命周期）见入口 main.cpp 顶部注释。
class SdkPlayer {
public:
    virtual ~SdkPlayer() {}

    // 开一路流：hwnd 来自 MonitorTile::videoHwnd()
    virtual bool startPlay(WId hwnd, const QString& channel) = 0;
    // 关一路流（先停流再隐藏窗口）
    virtual bool stopPlay(WId hwnd) = 0;
    // 退出前停全部
    virtual void stopAll() = 0;

    // 状态栏文案（由实现自己组织：模拟版显示帧数/吞消息数，真机显示连接状态）
    virtual QString statusText() const = 0;
};

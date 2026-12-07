#include "VideoWindow.h"

#include <QPainter>

VideoWindow::VideoWindow(QWidget* parent) : QWidget(parent) {
    // ★ 最小契约（见头文件注释）：
    //   有 HWND、Qt 不覆盖、系统不擦背景 —— 三样齐了，代理才能画、画了才留得住
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    setMinimumSize(120, 80);
}

void VideoWindow::setChannel(const QString& id, const QString& name) {
    m_channelId = id;
    m_channelName = name;
    update();
}

void VideoWindow::setProxied(bool on) {
    m_proxied = on;
    update();
}

void VideoWindow::paintEvent(QPaintEvent*) {
    if (m_proxied)
        return;   // 代理接管中：一个字都不画，画面全归代理（真机 = SDK）

    // 未接代理时的占位提示：方便观察“谁在画”；真机可整段删除
    QPainter p(this);
    p.fillRect(rect(), QColor(5, 9, 13));
    QFont f = font();
    f.setPixelSize(11);
    p.setFont(f);
    p.setPen(QColor(74, 88, 102));
    p.drawText(rect(), Qt::AlignCenter,
               QStringLiteral("未接代理\n等待 SDK 接管 HWND（%1）").arg(m_channelId));
}

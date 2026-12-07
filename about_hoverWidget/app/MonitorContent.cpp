#include "MonitorContent.h"

#include <QLabel>
#include <QPainter>
#include <QResizeEvent>
#include <QTimer>

#include "HoverBar.h"
#include "VideoWindow.h"

namespace {
const int kBarMargin = 8;
}

MonitorContent::MonitorContent(QWidget* parent) : QWidget(parent) {
    // 背景和 16:9 外框都在 paintEvent 里画，不需要 Qt 再擦一遍
    setAttribute(Qt::WA_OpaquePaintEvent);
    // 视频区：原生子窗口，铺满内容区
    m_videoHost = new VideoWindow(this);

    // 空闲占位：关闭这一路之后显示
    m_emptyHint = new QLabel(this);
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_emptyHint->setText(QStringLiteral("空闲 · 点「打开」恢复这一路"));
    m_emptyHint->setStyleSheet(QStringLiteral(
        "QLabel { color:#4a5b6c; background:#05090d;"
        "         border:1px dashed #2f4a63; }"));
    m_emptyHint->hide();

    // 悬浮按钮条：原生子窗口，浮在视频上面
    m_hoverBar = new HoverBar(this);
    m_hoverBar->hide();
    connect(m_hoverBar, &HoverBar::closeClicked, this, &MonitorContent::closeRequested);
    connect(m_hoverBar, &HoverBar::openClicked, this, &MonitorContent::openRequested);

    m_showTimer = new QTimer(this);
    m_showTimer->setSingleShot(true);
    m_showTimer->setInterval(120);          // 快速划过的鼠标不弹条
    connect(m_showTimer, &QTimer::timeout, this, [this]() { showBar(true); });

    m_hideTimer = new QTimer(this);
    m_hideTimer->setSingleShot(true);
    m_hideTimer->setInterval(320);          // 从视频挪到按钮上时不要立刻消失
    connect(m_hideTimer, &QTimer::timeout, this, [this]() { showBar(false); });

    layoutChildren();
}

void MonitorContent::setChannel(const QString& id, const QString& name) {
    m_videoHost->setChannel(id, name);
    m_emptyHint->setText(QStringLiteral("空闲 · %1 已关闭，点「打开」恢复").arg(id));
}

WId MonitorContent::videoHwnd() const {
    return m_videoHost->hwnd();   // 已经是 WA_NativeWindow，返回的就是真 HWND
}

void MonitorContent::setProxied(bool on) {
    m_videoHost->setProxied(on);
}

void MonitorContent::setOpen(bool open) {
    m_open = open;
    m_videoHost->setVisible(open);
    m_emptyHint->setVisible(!open);
    m_hoverBar->setOpenMode(open);
    layoutChildren();

    if (m_hoverBar->isVisible()) {
        m_hoverBar->setGeometry(barRect());
        m_hoverBar->raise();
    }
}

QRect MonitorContent::hoverRectGlobal() const {
    return QRect(mapToGlobal(QPoint(0, 0)), size());
}

void MonitorContent::setHovered(bool on) {
    if (m_hovered == on)
        return;

    m_hovered = on;
    if (on) {
        m_hideTimer->stop();
        if (!m_hoverBar->isVisible())
            m_showTimer->start();
    } else {
        m_showTimer->stop();
        m_hideTimer->start();
    }
}

void MonitorContent::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    layoutChildren();
}

QRect MonitorContent::barRect() const {
    // 贴画面区的右上角（不是内容区的右上角），留黑时按钮也跟着画面走
    const QRect ref = videoRect();
    const QSize s = HoverBar::barSize();
    return QRect(ref.right() - s.width() - kBarMargin, ref.top() + kBarMargin,
                 s.width(), s.height());
}

// 16:9 摆放：先按宽试探，超高再按高反推，最后居中，多出来的部分留黑。
// 2 路分屏时格子又宽又高，这里会明显看到上下留黑；4 路时几乎铺满。
QRect MonitorContent::videoRect() const {
    const QRect area = rect();
    if (area.width() <= 0 || area.height() <= 0)
        return area;

    const double aspect = 16.0 / 9.0;
    int w = area.width();
    int h = int(w / aspect);
    if (h > area.height()) {
        h = area.height();
        w = int(h * aspect);
    }
    return QRect(area.x() + (area.width() - w) / 2,
                 area.y() + (area.height() - h) / 2, w, h);
}

void MonitorContent::layoutChildren() {
    const QRect vr = videoRect();
    m_videoHost->setGeometry(vr); // 一次性设置「位置 + 大小」，坐标相对于父控件的客户区，不是屏幕。
    m_emptyHint->setGeometry(vr.adjusted(8, 8, -8, -8));

    if (m_hoverBar->isVisible()) {
        m_hoverBar->setGeometry(barRect());
        m_hoverBar->raise();
    }
}

void MonitorContent::paintEvent(QPaintEvent*) {
    QPainter p(this);

    // 留黑区域
    p.fillRect(rect(), QColor(5, 9, 13));

    // 画面区外框：让"16:9 的那块"看得见（这条线在原生视频窗之外，不会被盖住）
    p.setPen(QColor(27, 40, 54));
    p.setBrush(Qt::NoBrush);
    p.drawRect(videoRect().adjusted(0, 0, -1, -1));
}

void MonitorContent::showBar(bool on) {
    if (on) {
        m_hoverBar->setOpenMode(m_open);
        m_hoverBar->setGeometry(barRect());
        m_hoverBar->show();
        m_hoverBar->raise();
    } else {
        m_hoverBar->hide();
    }
}

#include "MonitorTitleBar.h"

#include <QFont>
#include <QPainter>

MonitorTitleBar::MonitorTitleBar(QWidget* parent) : QWidget(parent) {
    // 关键：高度固定。放进 QVBoxLayout 后它不会被拉伸，剩余空间全给内容区
    setFixedHeight(26);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // 整条自己铺满 → 不需要 Qt 的自动擦除
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void MonitorTitleBar::setChannel(const QString& id, const QString& name) {
    m_channelId = id;
    m_channelName = name;
    update();
}

void MonitorTitleBar::setActive(bool on) {
    if (m_active == on)
        return;
    m_active = on;
    update();
}

void MonitorTitleBar::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const QRect r = rect();

    // 背景
    p.fillRect(r, QColor(10, 19, 28));

    // 底部 1px 分割线：标题栏和内容区之间的"关联"只有这一条视觉线
    p.setPen(QColor(24, 36, 50));
    p.drawLine(0, r.height() - 1, r.width(), r.height() - 1);

    // 状态点
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(m_active ? QColor(47, 129, 247) : QColor(60, 74, 88));
    p.drawEllipse(QPoint(13, r.height() / 2), 3, 3);
    p.setRenderHint(QPainter::Antialiasing, false);

    // 通道名（超长省略，不自己截字符串）
    QFont nameFont = font();
    nameFont.setPixelSize(12);
    p.setFont(nameFont);
    p.setPen(m_active ? QColor(230, 240, 250) : QColor(200, 214, 226));
    const QRect nameRect(24, 0, qMax(40, r.width() - 110), r.height());
    p.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(m_channelName, Qt::ElideRight, nameRect.width()));

    // 编号：靠右对齐，不量文字宽度
    QFont codeFont = font();
    codeFont.setPixelSize(11);
    codeFont.setFamily(QStringLiteral("Consolas"));
    p.setFont(codeFont);
    p.setPen(QColor(92, 112, 133));
    p.drawText(QRect(0, 0, r.width() - 10, r.height()),
               Qt::AlignRight | Qt::AlignVCenter, m_channelId);
}

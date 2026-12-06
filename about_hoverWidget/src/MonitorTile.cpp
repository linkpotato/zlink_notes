#include "MonitorTile.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QVBoxLayout>

#include "MonitorContent.h"
#include "MonitorTitleBar.h"

MonitorTile::MonitorTile(int slot, QWidget* parent) : QWidget(parent), m_slot(slot) {
    // ★ 关键：格子里装着原生子窗口（VideoWindow / HoverBar），
    //   格子自己也必须是原生窗口。
    //   否则这两个子窗口会被 Qt 挂到"最近的"原生祖先（顶层窗口）上，
    //   切分屏时格子重新布局、它们却不跟手：4 路切 2 路就会看到
    //   视频占位停在旧位置、宽度还是老尺寸，甚至盖住别的格子。
    setAttribute(Qt::WA_NativeWindow);

    setMinimumSize(200, 130);
    setAutoFillBackground(true);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(13, 22, 32));
    setPalette(pal);

    m_title = new MonitorTitleBar(this);
    m_content = new MonitorContent(this);

    // 两段式垂直布局：标题栏固定高度，内容区吃满剩余
    QVBoxLayout* lay = new QVBoxLayout(this);
    lay->setContentsMargins(1, 1, 1, 1);   // 留 1px 给外框
    lay->setSpacing(0);
    lay->addWidget(m_title);
    lay->addWidget(m_content, 1);

    // 内容区的按钮只往上抛信号，不改状态
    connect(m_content, &MonitorContent::closeRequested,
            this, [this]() { emit closeRequested(m_slot); });
    connect(m_content, &MonitorContent::openRequested,
            this, [this]() { emit openRequested(m_slot); });
}

void MonitorTile::setChannel(const QString& id, const QString& name) {
    m_title->setChannel(id, name);
    m_content->setChannel(id, name);
}

void MonitorTile::setActive(bool on) {
    if (m_active == on)
        return;
    m_active = on;
    m_title->setActive(on);
    update();
}

void MonitorTile::setOpen(bool open) {
    m_content->setOpen(open);
}

QRect MonitorTile::contentHoverRect() const {
    return m_content->hoverRectGlobal();
}

void MonitorTile::setHovered(bool on) {
    m_content->setHovered(on);
}

void MonitorTile::mousePressEvent(QMouseEvent* event) {
    emit activated(m_slot);
    QWidget::mousePressEvent(event);
}

void MonitorTile::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const QRect r = rect();

    p.fillRect(r, QColor(13, 22, 32));

	// 为活动格子画 1px 边框，非活动格子不画边框（避免视觉干扰）
    QPen pen(m_active ? QColor(47, 129, 247) : QColor(27, 40, 54));
    pen.setWidth(1);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawRect(r.adjusted(0, 0, -1, -1));
}

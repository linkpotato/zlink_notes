#include "HoverBar.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>

HoverBar::HoverBar(QWidget* parent) : QWidget(parent) {
    setAttribute(Qt::WA_NativeWindow);
    setFixedSize(barSize());
    setStyleSheet(QStringLiteral(
        "QPushButton { background: transparent; border: none; color: #c9d6e3;"
        "              font-size: 12px; padding: 0; }"
        "QPushButton:hover { background: #22303f; border-radius: 3px; }"
        "QPushButton#closeBtn { color: #ff8b8b; }"
        "QPushButton#openBtn  { color: #7ee787; }"));

	// 样式一处按钮的背景，另一处按钮的文字颜色。按钮本身不画背景，避免遮住视频。
    m_close = new QPushButton(QStringLiteral("关闭"), this);
    m_close->setObjectName(QStringLiteral("closeBtn"));
    m_open = new QPushButton(QStringLiteral("打开"), this);
    m_open->setObjectName(QStringLiteral("openBtn"));

    m_close->setFixedSize(52, 22);
    m_open->setFixedSize(52, 22);

    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setContentsMargins(4, 3, 4, 3);
    lay->setSpacing(0);
    lay->addWidget(m_close);
    lay->addWidget(m_open);

    connect(m_close, &QPushButton::clicked, this, &HoverBar::closeClicked);
    connect(m_open, &QPushButton::clicked, this, &HoverBar::openClicked);

    setOpenMode(true);
}

QSize HoverBar::barSize() {
    return QSize(52 + 8, 22 + 6);   // 按钮 + 左右/上下内边距
}

void HoverBar::setOpenMode(bool open) {
    m_close->setVisible(open);
    m_open->setVisible(!open);
    setFixedSize(barSize());
}

void HoverBar::paintEvent(QPaintEvent*) {
    // 动态绘制按钮背景
    QPainter p(this);
    p.fillRect(rect(), QColor(17, 27, 38));
    p.setPen(QPen(QColor(47, 71, 98)));
    p.drawRect(rect().adjusted(0, 0, -1, -1));
}

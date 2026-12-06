#include "VideoWindow.h"

#include <QLinearGradient>
#include <QPainter>

VideoWindow::VideoWindow(QWidget* parent) : QWidget(parent) {
    // 完整例子里的关键一步：内容区里放的是原生窗口
    setAttribute(Qt::WA_NativeWindow);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAutoFillBackground(false);
    setMinimumSize(120, 80);
}

void VideoWindow::setChannel(const QString& id, const QString& name) {
    m_id = id;
    m_name = name;
    update();
}

void VideoWindow::paintEvent(QPaintEvent*) {
    QPainter p(this);
    const QRect r = rect();

    // 深色底：模拟视频画面
    QLinearGradient grad(0, 0, 0, r.height());
    grad.setColorAt(0.0, QColor(14, 31, 44));
    grad.setColorAt(1.0, QColor(4, 8, 12));
    p.fillRect(r, grad);

    // 通道号水印
    QFont wf = font();
    wf.setPixelSize(qBound(16, r.width() / 6, 56));
    wf.setBold(true);
    p.setFont(wf);
    p.setPen(QColor(18, 49, 67));
    p.drawText(r, Qt::AlignCenter, m_id);

    // 说明文字：画面太矮就不画，免得挤在一起
    if (r.height() >= 100) {
        QFont f = font();
        f.setPixelSize(10);
        p.setFont(f);
        p.setPen(QColor(43, 67, 86));
        p.drawText(r.adjusted(0, 0, 0, -10), Qt::AlignHCenter | Qt::AlignBottom,
                   QStringLiteral("视频占位 · 真机上这里由 SDK 绘制"));
    }
}

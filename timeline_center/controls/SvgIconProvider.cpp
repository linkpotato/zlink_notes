#include "SvgIconProvider.h"

#include <QApplication>
#include <QColor>
#include <QPainter>
#include <QSvgRenderer>

SvgIconProvider::SvgIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap) {
}

QPixmap SvgIconProvider::requestPixmap(const QString& id, QSize* size, const QSize& requested) {
    // id = "name/rrggbb"
    const QStringList parts = id.split('/');
    const QString name = parts.value(0);
    const QColor color(QStringLiteral("#") + parts.value(1));

    QSvgRenderer svg(QStringLiteral(":/qml/icons/%1.svg").arg(name));

    QSize logical = requested.isValid() ? requested : QSize(26, 26);
    if (size) *size = logical;
    if (!svg.isValid())
        return QPixmap();

    // 至少 6x 超采样 + 抗锯齿：边缘更平滑，显示时只缩小不放大。
    const qreal scale = qMax<qreal>(6.0, qApp->devicePixelRatio());
    const QSize physical(qRound(logical.width() * scale), qRound(logical.height() * scale));

    QPixmap pm(physical);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    svg.render(&p, QRectF(0, 0, physical.width(), physical.height()));

    // 用 SVG 的 alpha 通道当蒙版，整体刷成目标颜色（不依赖 SVG 里原本的 fill）。
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(pm.rect(), color);
    p.end();

    pm.setDevicePixelRatio(scale);
    return pm;
}

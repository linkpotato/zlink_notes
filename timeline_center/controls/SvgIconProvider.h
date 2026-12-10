#pragma once

#include <QQuickImageProvider>

// 运行时 SVG 染色：image://icon/<name>/<rrggbb>
//   - name 对应 :/qml/icons/<name>.svg（单色轮廓）
//   - rrggbb 是目标颜色（无 # 前缀）
//   用 QSvgRenderer 按 DPR 渲染，再用 SourceIn 把 alpha 当蒙版刷成目标色。
class SvgIconProvider : public QQuickImageProvider {
public:
    SvgIconProvider();

    QPixmap requestPixmap(const QString& id, QSize* size, const QSize& requested) override;
};

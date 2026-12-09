#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QString>
#include <QVector>
#include <QWidget>

// 录像段（回放文件区间），半开区间 [beginMs, endMs)。
// kind: 0 定时 / 1 移动侦测 / 2 告警
struct TimelineSegment
{
    qint64 beginMs = 0;
    qint64 endMs = 0;
    int kind = 0;
};

class QPainter;

// 中点固定为基准的时间轴（无播放头、无选区）。
//
// 坐标模型：
//   centerMs   中线对应的绝对时间（唯一基准）
//   span       当前档位对应的可见跨度
//   msPerPx = span / width
//   x(t) = width/2 + (t - centerMs) / msPerPx
//   t(x) = centerMs + (x - width/2) * msPerPx
//
// 交互：
//   - 中线固定在控件正中，永远表示 centerMs；
//   - 左键拖动平移内容，拖动后 centerMs 跟着变，中线不动；
//   - 滚轮按档位缩放（24h/12h/6h/2h/1h/12min），以中线为基准；
//   - 档位越小，刻度步长按比例变小：步长 = 可见跨度 / 12。
//     24h→2h, 12h→1h, 6h→30min, 2h→10min, 1h→5min, 12min→1min。
//
// 不含动画泵：拖动 1:1，缩放立即生效。
class CenterTimeline : public QWidget
{
    Q_OBJECT
public:
    explicit CenterTimeline(QWidget *parent = nullptr);

    void setDomain(qint64 beginMs, qint64 endMs);
    void setSegments(const QVector<TimelineSegment> &segs);
    void setCenterMs(qint64 ms);
    qint64 centerMs() const { return m_center; }

    // 跳转到某个时间点：把中心移到该时间，并发出 seekRequested。
    void seekTo(qint64 ms);

    void setZoomLevel(int level);
    int zoomLevel() const { return m_zoomLevel; }
    qint64 viewSpan() const { return zoomSpan(m_zoomLevel); }
    qint64 viewBegin() const { return m_center - viewSpan() / 2; }
    qint64 viewEnd() const { return m_center + viewSpan() / 2; }

    static int zoomLevelCount();
    static qint64 zoomSpan(int level);
    static QString zoomName(int level);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void centerChanged(qint64 centerMs);
    void zoomChanged(int level, qint64 spanMs);
    // 点击时间轴/seekTo 后发出，参数是跳转后的中心时间（已 clamp）。
    void seekRequested(qint64 centerMs);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    double msPerPx() const;
    double xAtMs(double t) const;
    double msAtX(double x) const;
    qint64 clampCenter(qint64 c) const;
    qint64 tickStep() const;

    void notifyCenter(bool force);
    void notifyZoom();

    void drawRuler(QPainter &p) const;
    void drawSegments(QPainter &p) const;
    void drawCenterMark(QPainter &p) const;
    void drawStatus(QPainter &p) const;

    static QColor kindColor(int kind);

    int trackTop() const { return 40; }
    int trackHeight() const { return 18; }
    int trackBottom() const { return trackTop() + trackHeight(); }

    qint64 m_domainBegin = 0;
    qint64 m_domainEnd = 86400000;

    qint64 m_center = 0;
    bool m_centerInitialized = false;
    int m_zoomLevel = 2; // 默认 6h

    QVector<TimelineSegment> m_segs;

    bool m_dragging = false;
    bool m_dragMoved = false;
    double m_pressX = 0.0;
    qint64 m_pressCenter = 0;

    QElapsedTimer m_centerClock; // centerChanged 50ms 节流
};

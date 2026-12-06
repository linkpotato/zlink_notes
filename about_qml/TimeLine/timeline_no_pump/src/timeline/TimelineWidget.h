#pragma once

#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

#include "TimelineTypes.h"

class QPainter;

// 回放时间轴（C++ QWidget 自绘，无动画泵版，基于 demos/14_timeline_cpp）。
//
// 和 14 的差别只有“时间上的状态”：
//   - 没有 16ms 泵、没有 m_targetMsPerPx / m_anchor* / m_zooming；
//   - 没有 m_posShown 平滑值，播放头直接用 m_pos；
//   - 滚轮/按钮/双击缩放立即生效，播放位置立即显示；
//   - 拖动仍然是 1:1 跟手；拖动/定位仍 50ms 节流，缩放每次立即 force。
// 结果是代码状态更少，但缩放是“跳变”，播放头按外部更新频率“跳步”。
//
// ── 坐标/计算模型（唯一真源）──────────────────────────────────────────────
//   m_viewBegin   视窗左边缘的绝对毫秒
//   m_msPerPx     每像素多少毫秒（缩放）
//   msAtX(x) = m_viewBegin + x * m_msPerPx
//   xAtMs(t) = (t - m_viewBegin) / m_msPerPx
//   viewSpan = m_msPerPx * max(1, width())
//   maxMsPerPx = max(20, domainSpan / width)
//   minMsPerPx = 20
//   viewBegin ∈ [domainBegin, domainEnd - viewSpan]
//   缩放锚点：缩放前后 B + anchorX*P 不变（一次算完，不做逐帧动画）
//
// ── 几何布局（建议高度 96）────────────────────────────────────────────────
//   y 0..20    刻度文字
//   y 20..34   主刻度线；y 26..32 小刻度线
//   y 40..58   录像带（trackTop=40，height=18）
//   y 58..     状态行
//   中线固定画在 x = width/2；段/刻度全部由 viewBegin+msPerPx 现算。
//
// ── 交互（§5 交互）──────────────────────────────────────────────────────
//   悬停            十字线 + 气泡
//   左键拖动        >3px 平移：只改 viewBegin，中线不动
//   左键单击        （<3px）定位到按下点，吸附段边界
//   刻度带拖动      拖播放头 / 点击定位
//   滚轮            立即缩放（默认中线锚点，setZoomAtCursor 可切光标）
//   Shift + 滚轮    平移
//   双击            缩放到该段 / 全天
//   + / - / 0       放大 / 缩小 / 全天
//
// ── 绘制顺序（§4 绘制）────────────────────────────────────────────────────
//   底 → 刻度 → 录像带 → 中线 → 悬停 → 状态 → 气泡（播放头默认不画）
//   后画的覆盖先画的；中线压在播放头之上。
//
// 相比 14 砍掉：动画泵、缩放补间、播放头平滑。相比 QML 版还砍掉：
// 惯性、跨出数据域平移、nowMs/followNow、缩略图、dragFps。
class TimelineWidget : public QWidget {
    Q_OBJECT
public:
    explicit TimelineWidget(QWidget* parent = nullptr);

    // 数据域：设置后重新 fit 到全天；end<=begin 时按 24h 兜底。
    void setDomain(qint64 beginMs, qint64 endMs);
    // 段：内部排序、重叠/相接合并（kind 取第一段）。
    void setSegments(const QVector<TimelineSegment>& segs);
    // 播放位置：立即生效，不补间。外部喂得越稀，播放头跳得越明显。
    void setPosition(qint64 ms);
    void setLive(bool live);                                 // 只影响状态行文案
    void setSnapEnabled(bool on);                            // 定位是否吸附边界

    // 视图：立即生效；span 会按缩放上下限 clamp；宽度为 0 时先挂起。
    void setView(qint64 beginMs, qint64 spanMs);
    qint64 viewBegin() const { return qint64(m_viewBegin); }
    qint64 viewSpan() const { return qint64(m_msPerPx * qMax(1, width())); }

    // 中线处时刻；setCenterMs 需要控件已有宽度（viewSpan>0）。
    qint64 centerMs() const { return qint64(m_viewBegin + viewSpan() / 2.0); }
    void setCenterMs(qint64 center);

    // 滚轮锚点：false=中线，true=光标。
    void setZoomAtCursor(bool on) { m_zoomAtCursor = on; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void zoomIn();
    void zoomOut();
    void zoomToFit();
    void zoomTo(qint64 beginMs, qint64 endMs);

signals:
    // 定位请求：点击/拖刻度时发出，时间已 clamp+吸附；拖动中 50ms 节流。
    void seekRequested(qint64 absMs);
    // 视窗变化：缩放/平移后发出；一次性操作 force，拖动中 50ms 节流。
    void viewChanged(qint64 beginMs, qint64 spanMs);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    // 鼠标状态机（§5 交互）。优先级：刻度带 > 平移。
    // 用 enum class：所有使用点必须写全 DragMode::xxx，避免和别处的同名常量撞名。
    enum class DragMode {
        NoDrag,
        ScrubDrag,      // 刻度带拖动播放头
        PendingPan,     // 左键按下但位移 <3px：松手=定位，超过=平移
        PanDrag         // 平移：只改 viewBegin
    };

    // ── 坐标换算（全组件只有这两个函数碰像素）──────────────────────────────
    double msAtX(double x) const { return m_viewBegin + x * m_msPerPx; }
    double xAtMs(double ms) const { return (ms - m_viewBegin) / m_msPerPx; }
    double clampedMs(double ms) const;
    double clampedBegin(double begin) const;
    double minMsPerPx() const;
    double maxMsPerPx() const;

    // ── 查找 / 吸附 ─────────────────────────────────────────────────────────
    int lowerBound(double ms) const;
    int segmentIndexAt(double ms) const;
    double snapTime(double ms) const;

    // ── 视图（不再有动画）───────────────────────────────────────────────────
    void clampView();       // 统一收敛：P、B
    void fitToWidth();      // P=max，B=domainBegin
    // 立即缩放：先把 target 夹到范围，再按锚点反算 B，一次完成。
    void applyZoom(double targetMsPerPx, double anchorX, double anchorMs);
    void notifyView(bool force);

    // ── 信号节流（50ms）─────────────────────────────────────────────────────
    void emitSeek(qint64 ms, bool force);

    // ── 绘制 ────────────────────────────────────────────────────────────────
    void drawRuler(QPainter& p) const;
    void drawSegments(QPainter& p) const;
    void drawPlayhead(QPainter& p) const;
    void drawCenterMark(QPainter& p) const;
    void drawHover(QPainter& p) const;
    void drawStatus(QPainter& p) const;
    void drawBubble(QPainter& p) const;
    QString kindText(double ms) const;
    static QString durationText(qint64 ms);
    static QColor kindColor(int kind);
    void updateCursor();

    // ── 布局 ────────────────────────────────────────────────────────────────
    int trackTop() const { return 40; }
    int trackHeight() const { return 18; }
    int trackBottom() const { return trackTop() + trackHeight(); }

    // ── 状态 ────────────────────────────────────────────────────────────────
    qint64 m_domainBeginMs = 0;
    qint64 m_domainEndMs = 86400000;

    double m_viewBegin = 0.0;      // 唯一真源：左边缘 + 缩放
    double m_msPerPx = 1000.0;
    bool   m_needFit = true;
    int    m_lastWidth = 0;

    bool   m_pendingView = false;  // 宽度为 0 时 setView/zoomTo 先挂起
    qint64 m_pendingViewBegin = 0;
    qint64 m_pendingViewSpan = 0;

    qint64 m_pos = 0;              // 播放位置：直接画，不做平滑
    bool   m_live = false;

    bool   m_snap = true;
    bool   m_zoomAtCursor = false;

    QVector<TimelineSegment> m_segs;

    int    m_hoverX = -1;
    int    m_hoverY = -1;
    double m_hoverMs = 0.0;
    bool   m_hoverValid = false;

    DragMode m_drag = DragMode::NoDrag;
    bool   m_dragMoved = false;
    double m_pressX = 0.0;
    double m_pressMs = 0.0;
    double m_pressBegin = 0.0;

    // 只有信号节流时钟，没有动画泵/帧计时器。
    QElapsedTimer m_seekClock;
    QElapsedTimer m_viewClock;
};

#include "CenterTimeline.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace
{

    // 档位从大到小；步长 = 当前跨度 / 12。
    const qint64 kZoomSpans[] = {
        24LL * 3600 * 1000, // 24h  → 2h 一个大刻度
        12LL * 3600 * 1000, // 12h  → 1h
        6LL * 3600 * 1000,  // 6h   → 30min
        2LL * 3600 * 1000,  // 2h   → 10min
        1LL * 3600 * 1000,  // 1h   → 5min
        12LL * 60 * 1000    // 12min→ 1min
    };
    const int kZoomCount = int(sizeof(kZoomSpans) / sizeof(kZoomSpans[0]));
    const char *const kZoomNames[] = {"24h", "12h", "6h", "2h", "1h", "12min"};

    const QColor kBg("#ffffff");
    const QColor kRulerMinor("#d0d7de");
    const QColor kRulerMajor("#8c959f");
    const QColor kRulerText("#57606a");
    const QColor kTrackBg("#eaeef2");
    const QColor kCenter("#0969da");
    const QColor kStatus("#57606a");
    const QColor kHint("#8c959f");

    const QFont &labelFont()
    {
        static const QFont f = []
        {
            QFont font(QStringLiteral("Microsoft YaHei"));
            font.setPixelSize(10);
            return font;
        }();
        return f;
    }

} // namespace

CenterTimeline::CenterTimeline(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus); // 支持 +/- 键换档
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setMinimumHeight(96);
    setCursor(Qt::ArrowCursor);
    m_centerClock.start();
}

QSize CenterTimeline::sizeHint() const
{
    return QSize(720, 96);
}

QSize CenterTimeline::minimumSizeHint() const
{
    return QSize(240, 96);
}

int CenterTimeline::zoomLevelCount()
{
    return kZoomCount;
}

qint64 CenterTimeline::zoomSpan(int level)
{
    return kZoomSpans[qBound(0, level, kZoomCount - 1)];
}

QString CenterTimeline::zoomName(int level)
{
    return QString::fromLatin1(kZoomNames[qBound(0, level, kZoomCount - 1)]);
}

void CenterTimeline::setDomain(qint64 beginMs, qint64 endMs)
{
    m_domainBegin = beginMs;
    m_domainEnd = (endMs > beginMs) ? endMs : beginMs + 86400000LL;

    if (!m_centerInitialized)
    {
        m_center = m_domainBegin + (m_domainEnd - m_domainBegin) / 2;
        m_centerInitialized = true;
    }
    m_center = clampCenter(m_center);

    update();
    notifyCenter(true);
    notifyZoom();
}

void CenterTimeline::setSegments(const QVector<TimelineSegment> &segs)
{
    QVector<TimelineSegment> list = segs;
    std::sort(list.begin(), list.end(), [](const TimelineSegment &a, const TimelineSegment &b)
              { return a.beginMs < b.beginMs; });

    m_segs.clear();
    for (const TimelineSegment &s : list)
    {
        if (s.endMs <= s.beginMs)
            continue;
        if (!m_segs.isEmpty() && s.beginMs <= m_segs.last().endMs)
        {
            m_segs.last().endMs = qMax(m_segs.last().endMs, s.endMs);
        }
        else
        {
            m_segs.append(s);
        }
    }
    update();
}

void CenterTimeline::setCenterMs(qint64 ms)
{
    const qint64 c = clampCenter(ms);
    if (c == m_center)
        return;
    m_center = c;
    m_centerInitialized = true;
    update();
    notifyCenter(true);
}

void CenterTimeline::seekTo(qint64 ms)
{
    setCenterMs(ms);
    emit seekRequested(m_center); // 即使已经在中心，也通知业务“跳到这里”
}

void CenterTimeline::setZoomLevel(int level)
{
    level = qBound(0, level, kZoomCount - 1);
    if (level == m_zoomLevel)
        return;
    m_zoomLevel = level;
    m_center = clampCenter(m_center); // 档位变化后中心可能贴边
    update();
    notifyZoom();
    notifyCenter(true);
}

double CenterTimeline::msPerPx() const
{
    return double(viewSpan()) / qMax(1, width());
}

double CenterTimeline::xAtMs(double t) const
{
    return width() / 2.0 + (t - double(m_center)) / msPerPx();
}

double CenterTimeline::msAtX(double x) const
{
    return double(m_center) + (x - width() / 2.0) * msPerPx();
}

// 中心允许的范围：保证 [center-span/2, center+span/2] 在 domain 内。
// span >= domainSpan 时无法同时贴两边，固定到 domain 中点。
qint64 CenterTimeline::clampCenter(qint64 c) const
{
    const qint64 span = viewSpan();
    const qint64 d = m_domainEnd - m_domainBegin;
    if (span >= d)
        return m_domainBegin + d / 2;

    const qint64 half = span / 2;
    return qBound(m_domainBegin + half, c, m_domainEnd - half);
}

// 大刻度 = 跨度的 1/12：24h→2h，12h→1h，6h→30min，2h→10min，1h→5min，12min→1min。
qint64 CenterTimeline::tickStep() const
{
    return qMax<qint64>(1, viewSpan() / 12);
}

void CenterTimeline::notifyCenter(bool force)
{
    if (!force && m_centerClock.elapsed() < 50)
        return;
    m_centerClock.restart();
    emit centerChanged(m_center);
}

void CenterTimeline::notifyZoom()
{
    emit zoomChanged(m_zoomLevel, viewSpan());
}

void CenterTimeline::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), kBg);
    if (width() <= 0)
        return;

    drawRuler(p);
    drawSegments(p);
    drawCenterMark(p);
    drawStatus(p);
}

void CenterTimeline::drawRuler(QPainter &p) const
{
    const int w = width();
    const qint64 vb = viewBegin();
    const qint64 ve = viewEnd();
    const qint64 step = tickStep();
    const qint64 minor = qMax<qint64>(1, step / 6); // 两个大刻度之间 5 个小刻度

    p.setFont(labelFont());

    qint64 tm = m_domainBegin + qint64(std::floor(double(vb - m_domainBegin) / double(step))) * step;
    for (int j = 0; tm <= ve && j < 200; ++j, tm += step)
    {
        if (tm >= vb)
        {
            const double x = std::round(xAtMs(double(tm))) + 0.5;

            // 大刻度：所有刻度顶部都在 y=2，长度向下体现。
            p.setPen(kRulerMajor);
            p.drawLine(QPointF(x, 2), QPointF(x, 18));

            // 时间文字在刻度下方。
            const QString label = QDateTime::fromMSecsSinceEpoch(tm).toString("HH:mm");
            p.setPen(kRulerText);
            const double labelX = qBound(45.0, x, qMax(45.0, double(w) - 45.0));
            p.drawText(QRectF(labelX - 45, 20, 90, 14), Qt::AlignHCenter | Qt::AlignVCenter, label);
        }

        // 每个大刻度后画 5 个小刻度；顶部同样在 y=2，
        // 长短在下方体现：第 3 个（正中间）比另外 4 个稍长。
        p.setPen(kRulerMinor);
        for (int k = 1; k <= 5; ++k)
        {
            const qint64 mt = tm + minor * k;
            if (mt < vb)
                continue;
            if (mt > ve)
                break;
            const double mx = std::round(xAtMs(double(mt))) + 0.5;
            const int bottom = (k == 3) ? 14 : 10;
            p.drawLine(QPointF(mx, 2), QPointF(mx, bottom));
        }
    }
}

void CenterTimeline::drawSegments(QPainter &p) const
{
    const int w = width();
    const qint64 vb = viewBegin();
    const qint64 ve = viewEnd();

    p.fillRect(QRect(0, trackTop(), w, trackHeight()), kTrackBg);
    if (m_segs.isEmpty())
        return;

    int lo = 0, hi = m_segs.size() - 1, start = m_segs.size();
    while (lo <= hi)
    {
        const int mid = (lo + hi) / 2;
        if (m_segs[mid].endMs > vb)
        {
            start = mid;
            hi = mid - 1;
        }
        else
            lo = mid + 1;
    }

    for (int i = start; i < m_segs.size(); ++i)
    {
        const TimelineSegment &s = m_segs[i];
        if (s.beginMs > ve)
            break;
        const qint64 b = qMax(s.beginMs, vb);
        const qint64 e = qMin(s.endMs, ve);
        if (e <= b)
            continue;

        int x1 = qRound(xAtMs(double(b)));
        int x2 = qRound(xAtMs(double(e)));
        if (x2 - x1 < 3)
            x2 = x1 + 3;
        p.fillRect(QRect(x1, trackTop(), x2 - x1, trackHeight()), kindColor(s.kind));
    }
}

void CenterTimeline::drawCenterMark(QPainter &p) const
{
    const double x = std::round(width() * 0.5) + 0.5;
    p.setPen(QPen(kCenter, 1));
    // 时间文字在刻度下方，中心线从文字下方开始，避免压住标签。
    p.drawLine(QPointF(x, 36), QPointF(x, trackBottom()));
}

void CenterTimeline::drawStatus(QPainter &p) const
{
    p.setFont(labelFont());

    const QString left = QStringLiteral("中心 ") + QDateTime::fromMSecsSinceEpoch(m_center).toString("yyyy-MM-dd HH:mm:ss");
    p.setPen(kStatus);
    p.drawText(QRect(6, trackBottom() + 4, width() / 2 - 6, 14),
               Qt::AlignLeft | Qt::AlignVCenter, left);

    QString right = QStringLiteral("视野 %1 · 拖动平移 · 滚轮换档")
                        .arg(zoomName(m_zoomLevel));
    const QFontMetrics fm(p.font());
    const int avail = qMax(10, width() / 2 - 6);
    p.setPen(kHint);
    p.drawText(QRect(width() / 2, trackBottom() + 4, avail, 14),
               Qt::AlignRight | Qt::AlignVCenter,
               fm.elidedText(right, Qt::ElideRight, avail));
}

QColor CenterTimeline::kindColor(int kind)
{
    if (kind == 1)
        return QColor("#bf8700");
    if (kind == 2)
        return QColor("#cf222e");
    return QColor("#0969da");
}

void CenterTimeline::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update(); // 中心/跨度不变，只是每像素毫秒变了
}

void CenterTimeline::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }
    m_dragging = true;
    m_dragMoved = false;
    m_pressX = event->pos().x();
    m_pressCenter = m_center;
    setCursor(Qt::ClosedHandCursor);
    setFocus(Qt::MouseFocusReason);
    event->accept();
}

void CenterTimeline::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_dragging)
        return;

    double dx = event->pos().x() - m_pressX;
    if (!m_dragMoved)
    {
        if (qAbs(dx) <= 3.0)
            return; // 3px 死区：没超过就还当点击
        m_dragMoved = true;
        // 吃掉死区，避免切入拖动时跳 3px。
        m_pressX += (dx > 0 ? 3.0 : -3.0);
        dx = event->pos().x() - m_pressX;
    }

    const qint64 target = qRound64(double(m_pressCenter) - dx * msPerPx());
    const qint64 c = clampCenter(target);
    if (c != m_center)
    {
        m_center = c;
        update();
        notifyCenter(false); // 状态行 50ms 节流
    }
    event->accept();
}

void CenterTimeline::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    if (m_dragging)
    {
        if (!m_dragMoved)
        {
            // 点击（或移动不超过 3px）：把点击处时间跳到中心。
            seekTo(qRound64(msAtX(event->pos().x())));
        }
        else
        {
            notifyCenter(true); // 拖动松手补发最终中心
        }
        m_dragging = false;
        m_dragMoved = false;
        setCursor(Qt::ArrowCursor);
    }
    event->accept();
}

void CenterTimeline::wheelEvent(QWheelEvent *event)
{
    const int dy = event->angleDelta().y();
    const int pix = event->pixelDelta().y();
    const double notches = (dy != 0) ? dy / 120.0 : pix / 40.0;
    if (qAbs(notches) < 1e-3)
    {
        event->accept();
        return;
    }

    // 向上滚 = 放大（档位变小）；向下滚 = 缩小。
    setZoomLevel(m_zoomLevel + (notches > 0 ? 1 : -1));
    event->accept();
}

void CenterTimeline::keyPressEvent(QKeyEvent *event)
{
    switch (event->key())
    {
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        setZoomLevel(m_zoomLevel + 1);
        return;
    case Qt::Key_Minus:
        setZoomLevel(m_zoomLevel - 1);
        return;
    case Qt::Key_0:
        setZoomLevel(0);
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

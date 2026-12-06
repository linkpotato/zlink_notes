// 时间轴 · C++ QWidget 单文件实现（demo 15，无动画泵）
//
// 一个 TimelineWidget 只对应这一个 .cpp。下面按职责分区，只是阅读导航，
// 不是把类拆到多个 cpp：
//   1. 生命周期 / 对外开关
//   2. 数据 / 坐标 / 吸附
//   3. 视窗 / 立即缩放 / 信号
//   4. 绘制
//   5. 交互
//
// 无动画泵：缩放/播放位置立即生效，拖动仍 1:1。

#include "TimelineWidget.h"

#include <QDateTime>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPolygonF>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

// 配色沿用 12_timeline_qml；C++ 里 rgba(...) 字符串 QColor 不认，
// 半透明一律写 QColor(r,g,b,a)，避免运行时拿到无效颜色（全黑/不透明）。
const QColor kBg("#0d131b");
const QColor kRulerMinor("#1d2a38");
const QColor kRulerMajor("#243447");
const QColor kRulerText("#8194a8");
const QColor kDayLine(44, 61, 82, 230);          // 跨天 00:00 的分隔线，0.9 alpha
const QColor kDayText("#6b8098");
const QColor kTrackBg("#151f2b");                // 录像带底色（空档也是这个色）
const QColor kHoverLine("#4a5f78");
const QColor kPlayhead("#f0f6fc");
const QColor kBubbleBg("#223040");
const QColor kBubbleText("#dbe6f2");
const QColor kStatusText("#8194a8");
const QColor kHintText("#4f6276");

// 缓存 10px 字体：paintEvent 每帧都会用到，避免反复构造 QFont。
// 函数内 static，第一次绘制时初始化（此时 QApplication 一定已存在）。
const QFont& labelFont() {
    static const QFont f = [] {
        QFont font(QStringLiteral("Microsoft YaHei"));
        font.setPixelSize(10);
        return font;
    }();
    return f;
}

// 刻度步长：从 1s 到 1 天的固定序列里，选第一个“屏幕上至少 minPx 宽”的步长。
// 这样放大到 20ms/px 时用 2s 刻度，缩到全天时自动跳到 3h/6h 刻度，标签不重叠。
// msPerPx 越大（看得越远），需要的步长越大；返回单位是毫秒。
qint64 pickStep(double msPerPx, int minPx) {
    static const qint64 steps[] = {
        1000, 2000, 5000, 10000, 15000, 30000,
        60000, 120000, 300000, 600000, 900000, 1800000,
        3600000, 7200000, 10800000, 21600000, 43200000, 86400000
    };
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i) {
        if (steps[i] / msPerPx >= minPx) return steps[i];
    }
    return steps[sizeof(steps) / sizeof(steps[0]) - 1];
}

} // namespace

// ===========================================================================
//  1. 生命周期 / 对外开关
// ===========================================================================

TimelineWidget::TimelineWidget(QWidget* parent)
    : QWidget(parent) {
    // 不开鼠标跟踪的话，悬停十字线/气泡只有按住键才会更新。
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);             // 让 Esc / +/-/0 能收到
    setAttribute(Qt::WA_OpaquePaintEvent, true); // 每帧整块重绘，不做背景擦除
    setMinimumHeight(96);

    // 两个节流时钟一开始就 start，之后只重置不判空，
    // 保证 QElapsedTimer::elapsed() 永远有定义。
    //   m_seekClock → seekRequested() 50ms 节流
    //   m_viewClock → viewChanged() 50ms 节流
    m_seekClock.start();
    m_viewClock.start();

    /*
	// 初始光标：Arrow。若去掉这行，控件会继承父控件/样式表的光标。
    如果去掉，唯一差别是：
        在第一次鼠标事件之前，光标可能继承父控件/样式表的光标；
        代码少一行，但“初始光标”变成隐式的。
    */
    updateCursor();   // 初始光标：Arrow（实现在 §5 交互）
}

// 非必须
QSize TimelineWidget::sizeHint() const {
    // 720 只是给布局的推荐值；高度锁 96（见文件头几何约定）。
    return QSize(720, 96);
}


// 非必须
QSize TimelineWidget::minimumSizeHint() const {
    // 最小宽度留给状态行和刻度标签；低于这个值刻度会自动变稀。
    return QSize(240, 96);
}

// 记录状态  标记文本（回放和实时的标记）
void TimelineWidget::setLive(bool live) {
    if (m_live == live) return;
    m_live = live;
    update();   // 只影响状态行“实时/回放”文案
}


// 设置吸附功能是否启用
void TimelineWidget::setSnapEnabled(bool on) {
    // 吸附只影响后续操作，不改动任何已显示的状态，所以不需要 update()。
    m_snap = on;
}

// ===========================================================================
//  2. 数据 / 坐标 / 吸附
// ===========================================================================

//  更新数据域：begin/end 是绝对毫秒，end<=begin 时按 24h 兜底。
/*
domainBegin / domainEnd   数据域：全局可用的数据范围
B / B + span              当前视窗：现在看到的那一段
fit                       一种特殊视窗：让视窗正好覆盖数据域
*/
void TimelineWidget::setDomain(qint64 beginMs, qint64 endMs) {
    // end 非法（<= begin）时按一天兜底，保证 viewSpan 有正区间。
	// 视野 span 0 时，缩放/拖动都没意义，绘制也会出错。
	// m_domainBegin/endMs 表示数据域的绝对毫秒，m_viewBegin/m_msPerPx 表示当前视窗的左边缘和缩放。
    m_domainBeginMs = beginMs;
    m_domainEndMs = (endMs > beginMs) ? endMs : beginMs + 86400000LL;

    // 先记 needFit 再 fit：宽度为 0（还没布局）时 fit 会挂起，等 resize 落地。
	// fitToWidth() 会把 m_needFit 置 false，保证 resizeEvent 不会重复 fit。
	// fitToWidth() 会把 m_viewBegin/m_msPerPx 置为全天，保证 resizeEvent 不会按 oldW/newW 缩放。
    m_needFit = true;
    if (width() > 0) fitToWidth();

    // 播放位置可能落在新域外：夹回来。
    m_pos = qBound(m_domainBeginMs, m_pos, m_domainEndMs);

    update();
    notifyView(true);
}

// 更新段：内部排序、重叠/相接合并（kind 取第一段）。
void TimelineWidget::setSegments(const QVector<TimelineSegment>& segs) {
    // 1) 复制后按 begin 排序：后面所有二分/查找都依赖有序。
    QVector<TimelineSegment> list = segs;
    std::sort(list.begin(), list.end(), [](const TimelineSegment& a, const TimelineSegment& b) {
        return a.beginMs < b.beginMs;
    });

    // 2) 丢弃空段；重叠或首尾相接的段合并成一段（kind 保留先出现的那段）。
    //    合并后保证 m_segs 严格有序且互不重叠，segmentIndexAt 才能只查前驱。
    m_segs.clear();
    for (const TimelineSegment& s : list) {
        if (s.endMs <= s.beginMs) continue;
        if (!m_segs.isEmpty() && s.beginMs <= m_segs.last().endMs) {
            m_segs.last().endMs = qMax(m_segs.last().endMs, s.endMs);
        } else {
            m_segs.append(s);
        }
    }
    update();
}

// 播放位置：立即生效，不补间。外部喂得越稀，播放头跳得越明显（demo 是 250ms 一次）。
void TimelineWidget::setPosition(qint64 ms) {
    // 无动画：夹到 domain 后立即生效。
    // 外部喂得越稀，播放头跳得越明显（demo 是 250ms 一次）。
    m_pos = qBound(m_domainBeginMs, ms, m_domainEndMs);
    update();
}

// 检查输入，避免外部传入非法的 domain/position，导致绘制出错。
// 时间夹到数据域：position 的最终边界。
// 把播放头收敛回数据域
double TimelineWidget::clampedMs(double ms) const {
    return qBound(double(m_domainBeginMs), ms, double(m_domainEndMs));
}

// 左边缘的合法范围：
//   span    = msPerPx * width
//   maxBegin= domainEnd - span
// 即保证视窗右边缘不超过 domainEnd；若一屏已经装下整个数据域
// （maxBegin <= domainBegin），就固定在最左，不再允许平移。
// 口语化表达：防止缩放后视窗跑到数据域外，保证左边缘在 [domainBegin, domainEnd-span]。
double TimelineWidget::clampedBegin(double begin) const {
    const double span = m_msPerPx * qMax(1, width());
    const double maxBegin = double(m_domainEndMs) - span;
    if (maxBegin <= double(m_domainBeginMs)) return double(m_domainBeginMs);
    return qBound(double(m_domainBeginMs), begin, maxBegin);
}

// 最细缩放：1 像素 = 20ms。再细没有业务意义，而且会放大刻度循环次数。
// 最小的像素时间精度即：每个像素至少能显示 20ms 的跨度，避免缩放过度导致刻度线和标签重叠。
double TimelineWidget::minMsPerPx() const {
    return 20.0;
}

// 最粗缩放：一屏正好 24 小时（domainSpan / width），即“全天”视图。
// qMax 与 min 比较是为了防极端宽窗口下 max < min 造成的倒挂。
// 最大的像素时间精度即：一屏正好显示全天，避免缩放过度导致刻度线和标签重叠。
// 即对应 fitToWidth()，把全天塞满一屏。
double TimelineWidget::maxMsPerPx() const {
    const double span = double(m_domainEndMs - m_domainBeginMs);
    return qMax(minMsPerPx(), span / qMax(1, width()));
}

// 二分：返回第一个 beginMs > ms 的下标（lower_bound 语义的下一个位置）。
// m_segs 有序且不重叠，所以 cursor 落在空档时：
//   i-1 = 左侧最近段，i = 右侧最近段。
// 二分法查找的时间复杂度 O(logN)，比线性扫描 O(N) 快得多，尤其是段数多时。
// 找到 segs内最近一个段的下标 i，seg[i-1] 是左侧最近段，seg[i] 是右侧最近段。
int TimelineWidget::lowerBound(double ms) const {
    int lo = 0, hi = m_segs.size();
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (double(m_segs[mid].beginMs) <= ms) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

// 查询所属的段：先找 begin <= ms 的最后一个段（i-1），再看 ms 是否还在它的 end 之前。
// 命中判断：先找 begin <= ms 的最后一个段（i-1），再看 ms 是否还在它的 end 之前。
// 因为段已合并，不会出现“前一段也覆盖 ms”的二义性；空档自然返回 -1。
int TimelineWidget::segmentIndexAt(double ms) const {
    const int i = lowerBound(ms) - 1;
    if (i >= 0 && ms < double(m_segs[i].endMs)) return i;
    return -1;
}

// 吸附：把“6 像素”换算成时间容差 tol = 6 * msPerPx，
// 只检查光标左右最近的几个边界（两侧段的 begin/end），找距离最近且 < tol 的。
// 只查邻居而不是全表：段有序，最近的边界一定在这几个里。
// 方便吸附特定区域的边界：
double TimelineWidget::snapTime(double ms) const {
    if (!m_snap || m_segs.isEmpty()) return ms;

    const double tol = 6.0 * m_msPerPx;
    double best = ms;
    double bestD = tol;

    const int i = lowerBound(ms);
    double cands[6];
    int n = 0;
    if (i - 1 >= 0) { cands[n++] = m_segs[i - 1].beginMs; cands[n++] = m_segs[i - 1].endMs; }
    if (i < m_segs.size()) cands[n++] = m_segs[i].beginMs;
    if (i - 2 >= 0) cands[n++] = m_segs[i - 2].endMs;
    if (i + 1 < m_segs.size()) cands[n++] = m_segs[i + 1].beginMs;

    for (int k = 0; k < n; ++k) {
        const double d = qAbs(cands[k] - ms);
        if (d < bestD) { bestD = d; best = cands[k]; }
    }
    return best;
}

// 区间内是否有录像片段识别
QString TimelineWidget::kindText(double ms) const {
    const int i = segmentIndexAt(ms);
    if (i < 0) return QStringLiteral("无录像");
    if (m_segs[i].kind == 1) return QStringLiteral("移动侦测");
    if (m_segs[i].kind == 2) return QStringLiteral("告警");
    return QStringLiteral("定时录像");
}

// ===========================================================================
//  3. 视窗 / 立即缩放 / 信号
// ===========================================================================

// 视窗状态的唯一收敛点：把“缩放 P、左边缘 B”收敛回合法范围。
//
// 【为什么要它】
//   视窗只由两个自由量决定：m_msPerPx（缩放 P）和 m_viewBegin（左边缘 B）。
//   改动这两个量的路径有四条：fitToWidth / applyZoom / setView / resizeEvent。
//   每条路径都是「先算出意图值」——而意图值随时可能越界：
//     · P 超出 [minMsPerPx, maxMsPerPx]（滚轮滚过头、zoomTo 窗口太小）；
//     · B 让视窗右边缘越过 domainEnd（缩放到贴着数据域尾部）；
//     · 宽度变化会让“一屏一天”的上限本身变化，原来合法的 P 又变得不合法。
//   如果每条路径各自写一份 clamp，逻辑会重复、且迟早出现“某条路径忘了夹”的不一致。
//   所以统一在这里裁决：调用方只负责表达“我要多少”，合法性由本函数保证。
//   ⇒ 约定：任何改动 P/B 的代码，改完必须调一次 clampView()，再 notifyView() + update()。
//   （平移不走这里：mouseMove/wheel 用 clampedBegin() 直接夹 B，等价于只做第 2 步。）
//
// 【收敛内容，顺序不能换】
//   1) P → [minMsPerPx, maxMsPerPx]：最细 1px=20ms，最粗一屏正好一天；
//   2) B → [domainBegin, domainEnd - P*width]：右边缘不出域，一屏装得下全天时固定最左。
//      必须先夹 P 再夹 B —— clampedBegin() 的上界是用 span = P*width 算出来的，
//      P 不合法时算出的 B 合法区间本身就是错的。
//
// 【副作用边界】
//   只收敛视窗状态：不改播放头、不发任何信号；
//   viewChanged 由调用方 notifyView 决定 force/节流，重绘由调用方 update() 负责。
//   因此对同一状态重复调用是幂等的（夹一次和夹两次结果相同）。
void TimelineWidget::clampView() {
    // 检查当前输入的点位是否合法
    m_msPerPx = qBound(minMsPerPx(), m_msPerPx, maxMsPerPx());  // ① 先夹缩放 P
    // 区间位置：左边缘 B 夹到 [domainBegin, domainEnd - P*width]，保证右边缘不出域。
    m_viewBegin = clampedBegin(m_viewBegin);                    // ② 再夹左边缘 B（依赖①的 P）
}

// 全天视图：P = Pmax = D/W，B = domainBegin。
// 宽度为 0 时先记 needFit，等 resizeEvent 落地。
void TimelineWidget::fitToWidth() {
    if (width() <= 0) { m_needFit = true; return; }
    m_needFit = false;
    m_msPerPx = maxMsPerPx();
    m_viewBegin = double(m_domainBeginMs);
    m_lastWidth = width();
    clampView();
    notifyView(true); // 推送变更信号到外部
    update();
}

// 立即缩放（无补间）：
//   1. 目标 P 夹到 [Pmin,Pmax]；
//   2. 用锚点反算 B，保证 anchorX 下的时刻不变；
//   3. 统一 clamp，发最终 viewChanged，重绘。
// 计算缩放完成后后的状态
// `anchorX` 是什么:
//      __屏幕上"不许动"的那个点的横坐标__，单位是像素，相对控件左边缘（0 = 最左，`width()` = 最右）。
void TimelineWidget::applyZoom(double targetMsPerPx, double anchorX, double anchorMs) {
    const double t = qBound(minMsPerPx(), targetMsPerPx, maxMsPerPx());
    if (qAbs(t - m_msPerPx) < 1e-9) return;

    m_msPerPx  = t;                                    // ③ 换缩放
    m_viewBegin = anchorMs - anchorX * m_msPerPx;      // ④ 反算左边缘：保住锚点
    clampView();                                       // ⑤ 统一夹 P/B
    notifyView(true);                                  // ⑥ 发 viewChanged
    update();                                          // ⑦ 重绘
}

// 缩放系列借口都是围绕中线，所以都是 width/2 作为锚点，保证中线时刻不变。
// 同时通过修改全局像素精度来实现缩放，保证缩放后中线时刻不变。
// 按钮缩放：以中线为锚，每次 0.6 倍（立即生效）。
void TimelineWidget::zoomIn() {
    const double c = qMax(1, width()) * 0.5;
    applyZoom(m_msPerPx * 0.6, c, msAtX(c));
}

void TimelineWidget::zoomOut() {
    const double c = qMax(1, width()) * 0.5;
    applyZoom(m_msPerPx / 0.6, c, msAtX(c));
}

// 全天：目标 Pmax，锚点 x=0 / ms=domainBegin。
void TimelineWidget::zoomToFit() {
    applyZoom(maxMsPerPx(), 0.0, double(m_domainBeginMs));
}

// 指定时间窗口：P = (end-begin)/W，锚点 x=0 / ms=begin。
// 宽度为 0 时先挂起，等 resizeEvent 应用。
void TimelineWidget::zoomTo(qint64 beginMs, qint64 endMs) {
    if (endMs <= beginMs) return;
    if (width() <= 0) {
        m_pendingView = true;
        m_pendingViewBegin = beginMs;
        m_pendingViewSpan = endMs - beginMs;
        return;
    }
    applyZoom(double(endMs - beginMs) / width(), 0.0, double(beginMs));
}

// 立即设置视窗：P = span/W，B = begin，再统一 clamp。
void TimelineWidget::setView(qint64 beginMs, qint64 spanMs) {
    if (spanMs <= 0) return;
    if (width() <= 0) {
        m_pendingView = true;
        m_pendingViewBegin = beginMs;
        m_pendingViewSpan = spanMs;
        return;
    }
    m_needFit = false;
    m_msPerPx = qBound(minMsPerPx(), double(spanMs) / width(), maxMsPerPx());
    m_viewBegin = double(beginMs);
    m_lastWidth = width();
    clampView();
    notifyView(true);
    update();
}

// 让中线落到指定时刻（保持当前可见跨度）。
// 控件还没有宽度时 viewSpan 不可信，直接忽略；等布局完成后再调用。
void TimelineWidget::setCenterMs(qint64 center) {
    if (width() <= 0) return;
    const qint64 s = viewSpan();
    if (s <= 0) return;
    setView(center - s / 2, s);
}

// 视窗信号 50ms 节流；force 用于一次性操作/松手。
void TimelineWidget::notifyView(bool force) {
    if (!force && m_viewClock.elapsed() < 50) return;
    m_viewClock.restart();
    emit viewChanged(qint64(m_viewBegin), viewSpan());
}

// 定位信号 50ms 节流；松手 force。
void TimelineWidget::emitSeek(qint64 ms, bool force) {
    if (!force && m_seekClock.elapsed() < 50) return;
    m_seekClock.restart();
    emit seekRequested(ms);
}

// 尺寸变化：保持可见跨度 P*W 不变，中心时刻不变。
// 没有动画，所以不需要处理 anchorX 的缩放。
// 窗口 resizeEvent 会带来的变化, 为窗口的 with
// 然后重新基于这个串一遍
void TimelineWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (width() <= 0) return;

    // 1) 之前因 width=0 挂起的 setView/zoomTo 先落地。
    if (m_pendingView) { // 之前因 width=0 挂起的 setView/zoomTo 先落地
        m_pendingView = false;
        // 下面两个值为 m_pendingView 的时候记录的状态值
        // m_pendingViewBegin/m_pendingViewSpan 可能不合法，clampView() 会夹。
        setView(m_pendingViewBegin, m_pendingViewSpan);
        m_lastWidth = width();
        return;
    }
    // 2) 首次布局 fit 到全天。
    if (m_needFit) { // 首次布局 fit 到全天
        fitToWidth();
        return;
    }
    // 3) 普通 resize：P 按 oldW/newW 缩放，中心不动。
    if (m_lastWidth > 0 && width() != m_lastWidth) { // 正常缩放入口
        const double f = double(m_lastWidth) / width();
        const double center = m_viewBegin + m_msPerPx * m_lastWidth * 0.5;
        m_msPerPx *= f;
        m_viewBegin = center - m_msPerPx * width() * 0.5;
        clampView();
        update();
    }
    m_lastWidth = width();
}

// ===========================================================================
//  4. 绘制
// ===========================================================================

void TimelineWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), kBg);
    if (width() <= 0) return;

    drawRuler(p); // 主要复杂点 1
    drawSegments(p); // 主要复杂点 2
    // drawPlayhead(p); // 中线聚焦的播放模式，这个不重要
    drawCenterMark(p);
    drawHover(p);
    drawStatus(p);
    drawBubble(p);
}

// 刻度带。计算顺序：
//   viewEnd = viewBegin + msPerPx*width        → 当前右边缘时刻
//   withDate = 可见 >=20h                      → 标签要带日期，否则只显示时分
//   major = pickStep(100/70px)                 → 主刻度步长
//   div = major/msPerPx >= 40 ? 4 : 1          → 小刻度是否四分（保证 >=10px 间隔）
//   minor = major/div
// 小刻度画 26..32，主刻度画 20..34，标签画在 y 1..19 居中。
// 循环都有上限（600/200），防止 domain 配置异常时死循环。
void TimelineWidget::drawRuler(QPainter& p) const {
    const int w = width();
    const qint64 viewEnd = qint64(m_viewBegin + m_msPerPx * w);
    const bool withDate = (m_msPerPx * w) >= 20.0 * 3600000.0;   // 看得见 20h 以上带日期

    const qint64 major = pickStep(m_msPerPx, withDate ? 100 : 70);
    const int div = (major / m_msPerPx >= 40.0) ? 4 : 1;
    const qint64 minor = qMax<qint64>(1, major / div);

    p.setFont(labelFont());

    // 小刻度
    if (div > 1) {
        p.setPen(kRulerMinor);
        qint64 t = qint64(std::ceil(m_viewBegin / double(minor))) * minor;
        for (int i = 0; t <= viewEnd && i < 600; ++i, t += minor) {
            const double x = std::round(xAtMs(double(t))) + 0.5;
            p.drawLine(QPointF(x, 26), QPointF(x, 32));
        }
    }

    // 主刻度 + 标签
    p.setPen(kRulerMajor);
    qint64 tm = qint64(std::ceil(m_viewBegin / double(major))) * major;
    for (int j = 0; tm <= viewEnd && j < 200; ++j, tm += major) {
        const double x = std::round(xAtMs(double(tm))) + 0.5;
        p.setPen(kRulerMajor);
        p.drawLine(QPointF(x, 20), QPointF(x, 34));

        QString label;
        const QDateTime dt = QDateTime::fromMSecsSinceEpoch(tm);
        // 标签精度跟步长走：看得见一天以上带日期；秒级刻度显示秒；
        // 其余显示时分。避免“00分”这种重复但无信息量的标签。
        if (withDate) label = dt.toString("MM-dd HH:mm");
        else if (major >= 86400000) label = dt.toString("MM-dd");
        else if (major < 60000) label = dt.toString("HH:mm:ss");
        else label = dt.toString("HH:mm");

        p.setPen(kRulerText);
        p.drawText(QRectF(x - 55, 1, 110, 18), Qt::AlignHCenter | Qt::AlignVCenter, label);
    }

    // 跨天：本地 00:00 加一根线 + 日期。
    // 只有可见跨度 >=6h 时才需要（更短时跨天线几乎不会出现在窗口里）。
    // 从 viewBegin 的次日 00:00 开始逐天加 24h；用本地时间构造，
    // 这样在有夏令时的时区也能落在“当地午夜”，而不是固定 86400s 偏移。
    if (m_msPerPx * w >= 6.0 * 3600000.0) {
        QDateTime day = QDateTime::fromMSecsSinceEpoch(qint64(m_viewBegin));
        QDate date = day.date().addDays(1);
        for (int k = 0; k < 40; ++k, date = date.addDays(1)) {
            const qint64 mid = QDateTime(date, QTime(0, 0)).toMSecsSinceEpoch();
            if (mid >= viewEnd) break;
            if (mid <= m_viewBegin) continue;
            const double x = std::round(xAtMs(double(mid))) + 0.5;
            p.setPen(kDayLine);
            p.drawLine(QPointF(x, 18), QPointF(x, trackBottom()));
            if (!withDate) {
                p.setPen(kDayText);
                p.drawText(QRectF(x - 30, 1, 60, 18), Qt::AlignHCenter | Qt::AlignVCenter,
                           QDateTime::fromMSecsSinceEpoch(mid).toString("MM-dd"));
            }
        }
    }
}

// 录像带：
//   1. 先铺底色（空档就是底色）；
//   2. 二分找到第一个 end > viewBegin 的段（前面的都看不见）；
//   3. 每段把 [begin,end] 夹到可见区间，x1/x2 由 xAtMs 现算；
//   4. 宽度不足 3px 时强制画 3px，缩到全天时 20 分钟的段也能看见；
//   5. 悬停段加一圈亮边，方便判断“这一段是定时还是侦测”。
void TimelineWidget::drawSegments(QPainter& p) const {
    const int w = width();
    const qint64 viewEnd = qint64(m_viewBegin + m_msPerPx * w);

    p.fillRect(QRect(0, trackTop(), w, trackHeight()), kTrackBg);
    if (m_segs.isEmpty()) return;

    const int hoverIdx = m_hoverValid ? segmentIndexAt(m_hoverMs) : -1;

    // 二分定位第一个可见段：一天几万条也只在可见范围内画
    int lo = 0, hi = m_segs.size() - 1, start = m_segs.size();
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (m_segs[mid].endMs > qint64(m_viewBegin)) { start = mid; hi = mid - 1; }
        else lo = mid + 1;
    }

    for (int i = start; i < m_segs.size(); ++i) {
        const TimelineSegment& s = m_segs[i];
        if (s.beginMs > viewEnd) break;
        const qint64 b = qMax(s.beginMs, qint64(m_viewBegin));
        const qint64 e = qMin(s.endMs, viewEnd);
        if (e <= b) continue;

        int x1 = qRound(xAtMs(double(b)));
        int x2 = qRound(xAtMs(double(e)));
        if (x2 - x1 < 3) x2 = x1 + 3;

        p.fillRect(QRect(x1, trackTop(), x2 - x1, trackHeight()), kindColor(s.kind));

        if (i == hoverIdx) {
            p.setPen(QPen(QColor("#dbe6f2"), 1));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(x1 + 0.5, trackTop() + 0.5, qMax(1, x2 - x1 - 1), trackHeight() - 1));
        }
    }
}

// 播放头：x 由当前位置 m_pos 现算（无平滑），
// 用 round+0.5 对齐 1px 线；顶部画一个小三角表示当前播放点。
// 位置在视窗外（< -2 或 > width+2）就不画，避免拖动时吓人。
void TimelineWidget::drawPlayhead(QPainter& p) const {
    const double x = std::round(xAtMs(m_pos)) + 0.5;
    if (x < -2 || x > width() + 2) return;

    p.setPen(QPen(kPlayhead, 1));
    p.drawLine(QPointF(x, 14), QPointF(x, trackBottom()));

    QPolygonF tri;
    tri << QPointF(x - 4, 12) << QPointF(x + 4, 12) << QPointF(x, 19);
    p.setPen(Qt::NoPen);
    p.setBrush(kPlayhead);
    p.drawPolygon(tri);
}

// 中线：永远画在 x = width/2，不参与平移/缩放的坐标计算。
//   中心时刻 centerMs = msAtX(width/2) = viewBegin + viewSpan/2
// 播放头和中线重合（|centerMs-m_pos| < 1.5s）时用绿色，
// 标签写“播放头”；否则蓝色，写“中心”。标签宽度按字体实测，x 夹在控件内。
// 因为中线在播放头之后绘制，两者重合时能看到标签而不会只剩白线。
void TimelineWidget::drawCenterMark(QPainter& p) const {
    const int cx = qRound(width() * 0.5);
    const double x = cx + 0.5;
    const double centerMs = msAtX(cx);
    const bool atPlayhead = qAbs(centerMs - m_pos) < 1500.0;

    QColor lineColor = atPlayhead ? QColor(65, 186, 65) : QColor(122, 162, 255);
    lineColor.setAlpha(210);
    p.setPen(QPen(lineColor, 1));
    p.drawLine(QPointF(x, 18), QPointF(x, trackBottom()));

    const QString text = (atPlayhead ? QStringLiteral("播放头 ")
                                    : QStringLiteral("中心 "))
                         + QDateTime::fromMSecsSinceEpoch(qint64(centerMs)).toString("HH:mm:ss");

    p.setFont(labelFont());
    const QFontMetrics fm(p.font());
    const int tw = fm.width(text) + 14;
    const int tw2 = qMax(2, width() - tw - 2);
    const int x0 = qBound(2, cx - tw / 2, tw2);

    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor(atPlayhead ? "#2f7a3c" : "#3c5a8c"), 1));
    p.setBrush(QColor(atPlayhead ? "#14301a" : "#18233a"));
    p.drawRoundedRect(QRectF(x0, 1, tw, 16), 3, 3);
    p.setPen(QColor(atPlayhead ? "#8ff09a" : "#b9cdf5"));
    p.drawText(QRectF(x0, 1, tw, 16), Qt::AlignCenter, text);
    p.setRenderHint(QPainter::Antialiasing, false);
}

// 悬停十字线：竖线覆盖录像带上沿到带底，交点画 2px 白点。
// 平移中（DragMode::PanDrag）不画，避免拖动时满屏线；悬停时刻本身由 Input 层维护。
void TimelineWidget::drawHover(QPainter& p) const {
    if (!m_hoverValid || m_drag == DragMode::PanDrag) return;

    const double x = std::round(double(m_hoverX)) + 0.5;
    p.setPen(QPen(kHoverLine, 1));
    p.drawLine(QPointF(x, trackTop() - 2), QPointF(x, trackBottom()));

    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawEllipse(QPointF(x, trackTop() + trackHeight() / 2.0), 2.0, 2.0);
    p.setRenderHint(QPainter::Antialiasing, false);
}

// 状态行：左边“实时/回放 + 播放头绝对时间”，右边固定操作提示。
// 两半各占一半宽度；右侧用 elidedText，窗口拉窄时先丢尾部而不是挤爆布局。
void TimelineWidget::drawStatus(QPainter& p) const {
    p.setFont(labelFont());
    const QString left = (m_live ? QStringLiteral("实时") : QStringLiteral("回放"))
                       + QStringLiteral(" · ")
                       + QDateTime::fromMSecsSinceEpoch(qint64(m_pos)).toString("yyyy-MM-dd HH:mm:ss");
    p.setPen(kStatusText);
    p.drawText(QRect(6, trackBottom() + 4, width() / 2 - 6, 14),
               Qt::AlignLeft | Qt::AlignVCenter, left);

    const QString right = QStringLiteral("拖动平移 · 单击定位 · 滚轮绕中线缩放");

    const QFontMetrics fm(p.font());
    const int avail = qMax(10, width() / 2 - 6);
    p.setPen(kHintText);
    p.drawText(QRect(width() / 2, trackBottom() + 4, avail, 14),
               Qt::AlignRight | Qt::AlignVCenter,
               fm.elidedText(right, Qt::ElideRight, avail));
}

// 悬停气泡：
//   text = HH:mm:ss + 录像类型 [+/- 与播放头的差值（>=1s 才显示）]
//   宽度 = 字体实测宽度 + 12（左右各 6 内边距），高 16，圆角 3
//   x 以鼠标为中心，夹在 [2, width-bw-2]；y 默认在顶部（1），
//   鼠标在录像带下方时放 trackBottom+3，避免挡住光标。
// 气泡最后画，会压住刻度/中线标签，保证提示可读。
void TimelineWidget::drawBubble(QPainter& p) const {
    if (!m_hoverValid || m_drag == DragMode::PanDrag) return;

    const QString text = QDateTime::fromMSecsSinceEpoch(qint64(m_hoverMs)).toString("HH:mm:ss")
                       + QStringLiteral("  ") + kindText(m_hoverMs)
                       + [this]() {
                             const qint64 d = qint64(m_hoverMs) - qint64(m_pos);
                             if (qAbs(d) < 1000) return QString();
                             return QStringLiteral("  ") + (d > 0 ? "+" : "-") + durationText(d);
                         }();

    p.setFont(labelFont());
    const QFontMetrics fm(p.font());
    const int bw = fm.width(text) + 12;
    const int bh = 16;
    int x = qBound(2, m_hoverX - bw / 2, qMax(2, width() - bw - 2));
    const int y = (m_hoverY >= trackBottom()) ? trackBottom() + 3 : 1;

    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(kBubbleBg);
    p.drawRoundedRect(QRectF(x, y, bw, bh), 3, 3);
    p.setPen(kBubbleText);
    p.drawText(QRectF(x, y, bw, bh), Qt::AlignCenter, text);
    p.setRenderHint(QPainter::Antialiasing, false);
}

// 类型 → 颜色：定时蓝、移动侦测黄、告警红（与 QML 版一致）。
QColor TimelineWidget::kindColor(int kind) {
    if (kind == 1) return QColor("#d29922");
    if (kind == 2) return QColor("#f85149");
    return QColor("#2f81f7");
}

// 毫秒 → HH:mm:ss；取绝对值，调用方负责符号（气泡里的 +/-）。
QString TimelineWidget::durationText(qint64 ms) {
    const qint64 s = qAbs(ms) / 1000;
    const qint64 hh = s / 3600;
    const qint64 mm = (s % 3600) / 60;
    const qint64 ss = s % 60;
    return QString("%1:%2:%3")
        .arg(hh, 2, 10, QLatin1Char('0'))
        .arg(mm, 2, 10, QLatin1Char('0'))
        .arg(ss, 2, 10, QLatin1Char('0'));
}

// ===========================================================================
//  5. 交互
// ===========================================================================

void TimelineWidget::mousePressEvent(QMouseEvent* event) {
    // 只接左键：本控件的拖动都要回调外部（seek / 平移请求），
    // 中键、右键没有对应业务，交给基类，避免"能拖但没有任何产出"的无效手势。
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    event->accept(); // 只接收左键，避免基类处理后弹出右键菜单

    // 获取当前的位置
    const int x = event->pos().x();
    const int y = event->pos().y();

    // press state
    m_pressX = x;
    m_pressMs = msAtX(x);
    m_pressBegin = m_viewBegin;
    
    // drag state
    m_dragMoved = false;

    // hover state
    m_hoverX = x;
    m_hoverY = y;
    m_hoverMs = clampedMs(m_pressMs);
    m_hoverValid = true;

    setFocus(Qt::MouseFocusReason); // 用户用鼠标点了这个控件，请把键盘焦点交给它

    if (y < trackTop() - 2) {
        // 刻度带：按下即定位，拖动连续跟随
        // 左键需要关联焦点事件，这个状态下不绘制焦点
        m_drag = DragMode::ScrubDrag;
        const qint64 ms = qint64(clampedMs(snapTime(m_pressMs)));
        m_pos = ms;
        emitSeek(ms, true);
        update();
        return;
    }

    m_drag = DragMode::PendingPan;
    setCursor(Qt::ClosedHandCursor);
}

// 移动：先更新悬停（十字线/气泡），再按状态机分支。
//   DragMode::PendingPan 超过 3px → DragMode::PanDrag，真正的平移用绝对位移公式；
//   DragMode::ScrubDrag  连续 seek（50ms 节流），播放头 m_pos 同步跟手。
// 所有分支都直接改“时间/视窗”状态，绘制由 update() 触发。
void TimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    const int x = event->pos().x();
    const int y = event->pos().y();

    m_hoverX = x;
    m_hoverY = y;
    m_hoverMs = clampedMs(msAtX(x));
    m_hoverValid = true;

    switch (m_drag) {
    case DragMode::PendingPan: {
        // 左键按下先不动：移动超过 3px 才转平移，否则松手当单击定位
        if (qAbs(x - m_pressX) <= 3.0) { update(); updateCursor(); return; }
        m_drag = DragMode::PanDrag;
        // fallthrough
    }
    case DragMode::PanDrag: {
        double dx = x - m_pressX;
        if (!m_dragMoved) {
            if (qAbs(dx) <= 3.0) { setCursor(Qt::ClosedHandCursor); return; }
            m_dragMoved = true;
            // 把 3px 死区吃掉：以“越过阈值的位置”为新起点，避免切换瞬间跳 3px。
            // 代价是内容比手指滞后 3px，但这是死区换来的稳定。
            m_pressX += (dx > 0 ? 3.0 : -3.0);
            dx = x - m_pressX;
        }
        // 绝对位移：viewBegin = 按下时的左边缘 - 鼠标横向位移*msPerPx。
        // 不写 viewBegin -= dx，避免多次 move 累加造成漂移。
        m_viewBegin = clampedBegin(m_pressBegin - dx * m_msPerPx);
        notifyView(false);
        update();
        setCursor(Qt::ClosedHandCursor);
        return;
    }
    case DragMode::ScrubDrag: {
        const qint64 ms = qint64(clampedMs(snapTime(msAtX(x))));
        m_pos = ms;
        emitSeek(ms, false);
        update();
        return;
    }
    case DragMode::NoDrag:
    default:
        update();
        break;
    }

    updateCursor();
}

// 松手：
//   DragMode::PendingPan 没超过阈值 = 单击定位（到按下点，不是松手点）；
//   DragMode::PanDrag 只补发一次 viewChanged，不回写播放位置；
//   刻度带补发一次 force 信号，保证上层拿到最终值。
void TimelineWidget::mouseReleaseEvent(QMouseEvent* event) {
    const int x = event->pos().x();

    switch (m_drag) {
    case DragMode::PanDrag:
        notifyView(true);
        setCursor(Qt::ArrowCursor);
        break;
    case DragMode::ScrubDrag: {
        const qint64 ms = qint64(clampedMs(snapTime(msAtX(x))));
        m_pos = ms;
        emitSeek(ms, true);
        break;
    }
    case DragMode::PendingPan: {
        // 没有拖动 = 单击定位
        const qint64 ms = qint64(clampedMs(snapTime(m_pressMs)));
        m_pos = ms;
        emitSeek(ms, true);
        break;
    }
    case DragMode::NoDrag:
    default:
        break;
    }

    m_drag = DragMode::NoDrag;
    m_dragMoved = false;
    updateCursor();
    update();
}

// 双击：
//   命中录像段 → 缩放到 [begin-pad, end+pad]，pad = max(30s, 段长/10)，
//   前后各留一点上下文，不会把段边缘贴死在窗口边；
//   空白处 → 回到全天。缩放立即生效（无补间）。
void TimelineWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;

    const int idx = segmentIndexAt(msAtX(event->pos().x()));
    if (idx >= 0) {
        const TimelineSegment& s = m_segs[idx];
        const qint64 len = s.endMs - s.beginMs;
        const qint64 pad = qMax<qint64>(30000, len / 10);
        zoomTo(s.beginMs - pad, s.endMs + pad);
    } else {
        zoomToFit();
    }
    event->accept();
}

// 滚轮：
//   一格 = angleDelta 120（触控板给 pixelDelta，40px 约等于一格）；
//   缩放系数 0.85^notches：一格缩 15%，连续滚是乘法叠加，手感均匀；
//   默认锚点 x=width/2（中线），即“中线处的时刻不动、内容缩放”；
//   setZoomAtCursor(true) 时用光标 x 作锚点；
//   每次滚轮立即生效，连续滚就是连续就地缩放（没有动画目标可叠加）；
//   Shift+滚轮 = 平移，60px/格（pixelDelta 时按实际像素）。
// 所有修改最后都经 clampBegin/clampView，不会把视窗拖出数据域。
void TimelineWidget::wheelEvent(QWheelEvent* event) {
    const int dy = event->angleDelta().y();
    const int pixY = event->pixelDelta().y();
    const double notches = (dy != 0) ? dy / 120.0 : pixY / 40.0;
    if (qAbs(notches) < 1e-3) { event->accept(); return; }

    if (event->modifiers() & Qt::ShiftModifier) {
        const double deltaPx = (pixY != 0) ? pixY : notches * 60.0;
        m_viewBegin = clampedBegin(m_viewBegin - deltaPx * m_msPerPx);
        notifyView(false);
        update();
    } // shift 滚轮 = 平移 
    else {
        // 锚点默认中线；一次算完新的 P/B，不做逐帧动画。
        // 缩放系数 0.85^notches：一格约缩 15%，多格是乘法叠加。
        const double ax = m_zoomAtCursor ? event->pos().x() : qMax(1, width()) * 0.5;
        const double anchorMs = msAtX(ax);
        applyZoom(m_msPerPx * std::pow(0.85, notches), ax, anchorMs);
    } // 普通滚轮 = 缩放
    event->accept();
}

// 离开控件：清悬停状态并重绘（否则十字线/气泡会留在原地）。
void TimelineWidget::leaveEvent(QEvent* event) {
    m_hoverValid = false;
    m_hoverX = -1;
    m_hoverY = -1;
    setCursor(Qt::ArrowCursor);
    update();
    QWidget::leaveEvent(event);
}

// 键盘：+ / = 放大，- 缩小，0 全天。其余交给基类。
void TimelineWidget::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Plus:
    case Qt::Key_Equal:
        zoomIn();
        return;
    case Qt::Key_Minus:
        zoomOut();
        return;
    case Qt::Key_0:
        zoomToFit();
        return;
    default:
        break;
    }
    QWidget::keyPressEvent(event);
}

// 光标形状（优先级从上到下）：
//   拖动中：平移=ClosedHand；
//   悬停：录像带内=OpenHand，其余=Arrow。
void TimelineWidget::updateCursor() {
    // setCursor 用于鼠标转为特定结构的光标
    if (m_drag == DragMode::PanDrag || m_drag == DragMode::PendingPan) { setCursor(Qt::ClosedHandCursor); return; }

    if (m_hoverValid && m_hoverY >= trackTop() - 2 && m_hoverY <= trackBottom() + 2) {
        setCursor(Qt::OpenHandCursor);
        return;
    }
    setCursor(Qt::ArrowCursor);
}

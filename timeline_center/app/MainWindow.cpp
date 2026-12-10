#include "MainWindow.h"

#include "DemoData.h"
#include "controls/PlaybackControlBar.h"
#include "timeline/CenterTimeline.h"

#include <QApplication>
#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QPixmap>
#include <QProgressBar>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent) {
    setWindowTitle(QStringLiteral("回放时间轴 · C++ 进度条 + QML 图标按钮"));
    resize(1120, 290);
    setMinimumSize(760, 260);
    setStyleSheet(QStringLiteral(
        "QWidget{background:#f6f8fa;color:#1f2328;}"
        "QLabel#title{color:#1f2328;font-size:13px;font-weight:bold;}"
        "QLabel#sub{color:#6e7781;font-size:11px;padding-left:10px;}"
        "QLabel#status{color:#57606a;font-size:11px;}"
        "QProgressBar{border:1px solid #d0d7de;border-radius:3px;background:#eaeef2;}"
        "QProgressBar::chunk{background:#0969da;border-radius:2px;}"));

    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(250);          // 回放：1x，每 250ms 推 250ms

    buildUi();

    const QDateTime now = QDateTime::currentDateTime();
    m_dayBegin = QDateTime(now.date(), QTime(0, 0)).toMSecsSinceEpoch();
    m_dayEnd = m_dayBegin + 86400000LL;

    m_timeline->setDomain(m_dayBegin, m_dayEnd);
    m_timeline->setSegments(demo::mockDay(m_dayBegin));
    m_timeline->setCenterMs(m_dayBegin + 12LL * 3600 * 1000);   // 中午 12:00
    m_timeline->setZoomLevel(2);                              // 6h

    refreshStatus();
    updateProgress();
}

void MainWindow::buildUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(7);

    QHBoxLayout* bar = new QHBoxLayout;
    QLabel* title = new QLabel(QStringLiteral("回放时间轴 · 中点固定"));
    title->setObjectName("title");
    QLabel* sub = new QLabel(QStringLiteral("拖动平移 · 单击跳转 · 滚轮/按钮缩放"));
    sub->setObjectName("sub");
    bar->addWidget(title);
    bar->addWidget(sub);
    bar->addStretch(1);
    root->addLayout(bar);

    m_timeline = new CenterTimeline(this);
    m_timeline->setFixedHeight(96);
    root->addWidget(m_timeline);

    // C++ 进度条：当前中心在可移动范围里的位置。
    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 1000);
    m_progress->setTextVisible(false);
    m_progress->setFixedHeight(6);
    root->addWidget(m_progress);

    // 自包含控制区：QML 图标按钮条（内部持有 QQuickWidget + QML 资源）。
    m_control = new PlaybackControlBar(this);
    root->addWidget(m_control);

    m_status = new QLabel(this);
    m_status->setObjectName("status");
    root->addWidget(m_status);

    connect(m_timeline, &CenterTimeline::centerChanged, this, [this](qint64) {
        updateProgress();
        refreshStatus();
    });
    connect(m_timeline, &CenterTimeline::zoomChanged, this, [this](int, qint64) {
        updateProgress();
        refreshStatus();
    });

    connect(m_control, &PlaybackControlBar::modeChanged, this, &MainWindow::onModeChanged);
    connect(m_control, &PlaybackControlBar::stepRequested, this, [this](qint64 delta) {
        m_timeline->setCenterMs(m_timeline->centerMs() + delta);
    });
    connect(m_control, &PlaybackControlBar::zoomStepRequested, this, [this](int delta) {
        m_timeline->setZoomLevel(m_timeline->zoomLevel() + delta);
    });
    connect(m_playTimer, &QTimer::timeout, this, &MainWindow::tick);
}

void MainWindow::refreshStatus() {
    const QString center = demo::clockText(m_timeline->centerMs());
    const QString span = CenterTimeline::zoomName(m_timeline->zoomLevel());
    QString mode = QStringLiteral("空闲");
    if (m_control->mode() == 1) mode = QStringLiteral("回放");
    else if (m_control->mode() == 2) mode = QStringLiteral("实时");

    m_status->setText(QStringLiteral("中心 %1    视野 %2    模式 %3    拖动平移 · 单击跳转")
                          .arg(center, span, mode));
    m_control->setZoomText(span);
    m_control->setTimeText(QDateTime::fromMSecsSinceEpoch(m_timeline->centerMs())
                               .toString("HH:mm:ss.zzz"));
}

void MainWindow::updateProgress() {
    const qint64 lo = minCenter();
    const qint64 hi = maxCenter();
    if (hi <= lo) {
        m_progress->setValue(0);
        return;
    }
    const double ratio = double(m_timeline->centerMs() - lo) / double(hi - lo);
    m_progress->setValue(qBound(0, qRound(ratio * 1000.0), 1000));
}

qint64 MainWindow::minCenter() const {
    const qint64 span = m_timeline->viewSpan();
    const qint64 d = m_dayEnd - m_dayBegin;
    if (span >= d) return m_dayBegin + d / 2;
    return m_dayBegin + span / 2;
}

qint64 MainWindow::maxCenter() const {
    const qint64 span = m_timeline->viewSpan();
    const qint64 d = m_dayEnd - m_dayBegin;
    if (span >= d) return m_dayBegin + d / 2;
    return m_dayEnd - span / 2;
}

void MainWindow::onModeChanged() {
    m_playTimer->stop();

    if (m_control->mode() == 1) {                       // 回放
        if (m_timeline->centerMs() >= maxCenter())
            m_timeline->setCenterMs(minCenter());       // 到尾巴再按开始，从头回放
        m_playTimer->start();
    } else if (m_control->mode() == 2) {                // 实时
        m_timeline->setCenterMs(QDateTime::currentMSecsSinceEpoch());
        m_playTimer->start();
    }
    refreshStatus();
}

void MainWindow::tick() {
    const int mode = m_control->mode();
    if (mode == 1) {                                    // 回放
        const qint64 hi = maxCenter();
        qint64 next = m_timeline->centerMs() + m_playTimer->interval();   // 1x
        if (next >= hi) {
            next = hi;
            m_control->setMode(0);                      // 到末尾自动结束
        }
        m_timeline->setCenterMs(next);
    } else if (mode == 2) {                             // 实时
        m_timeline->setCenterMs(QDateTime::currentMSecsSinceEpoch());
    }
}

bool MainWindow::saveShot(const QString& path) {
    resize(1120, 290);
    ensurePolished();
    show();
    if (QLayout* l = layout()) l->activate();
    QApplication::processEvents();

    refreshStatus();
    updateProgress();
    QPixmap pm(size());
    pm.fill(QColor("#f6f8fa"));
    render(&pm);
    return pm.save(path);
}

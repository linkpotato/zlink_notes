#include "MainWindow.h"

#include "DemoData.h"
#include "timeline/TimelineWidget.h"

#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QWidget(parent) {
    setWindowTitle(QStringLiteral("回放时间轴 · C++ QWidget 无动画泵版"));
    resize(1120, 196);
    setMinimumSize(760, 176);
    setStyleSheet(QStringLiteral(
        "QWidget{background:#0b1017;color:#c9d6e3;}"
        "QLabel#title{color:#dbe6f2;font-size:13px;font-weight:bold;}"
        "QLabel#sub{color:#5f7186;font-size:11px;padding-left:10px;}"
        "QLabel#status{color:#7f93a8;font-size:11px;}"
        "QLabel#speed{color:#7f93a8;font-size:11px;}"
        "QPushButton{background:#1b2733;border:1px solid #2b3b4d;border-radius:4px;"
        "padding:4px 12px;color:#c9d6e3;}"
        "QPushButton:hover{background:#22303f;}"
        "QPushButton:pressed{background:#2b3b4d;}"
        "QComboBox{background:#1b2733;border:1px solid #2b3b4d;border-radius:4px;"
        "padding:3px 8px;color:#c9d6e3;min-width:52px;}"
        "QComboBox QAbstractItemView{background:#15202c;color:#c9d6e3;"
        "selection-background-color:#2b3b4d;}"));

    // 数据域取“今天 00:00 ~ 明天 00:00”，播放头放在 09:37:12：
    // 初始视窗 = [09:37-3h, 09:37+3h]，正好 6 小时，中线与播放头重合。
    const QDateTime now = QDateTime::currentDateTime();
    m_dayBegin = QDateTime(now.date(), QTime(0, 0)).toMSecsSinceEpoch();
    m_dayEnd = m_dayBegin + 86400000LL;
    m_pos = m_dayBegin + (9LL * 3600 + 37 * 60 + 12) * 1000;   // 09:37:12

    buildUi();
    refreshStatus();
}

void MainWindow::buildUi() {
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(8);

    QHBoxLayout* bar = new QHBoxLayout;
    QLabel* title = new QLabel(QStringLiteral("回放时间轴"));
    title->setObjectName("title");
    QLabel* sub = new QLabel(QStringLiteral("基于 14 去掉动画泵 · 缩放/播放头立即生效"));
    sub->setObjectName("sub");
    bar->addWidget(title);
    bar->addWidget(sub);
    bar->addStretch(1);

    QPushButton* btnOut = new QPushButton(QStringLiteral("缩小"));
    QPushButton* btnIn = new QPushButton(QStringLiteral("放大"));
    QPushButton* btnFit = new QPushButton(QStringLiteral("全天"));
    m_playButton = new QPushButton(QStringLiteral("暂停"));
    QLabel* speedLabel = new QLabel(QStringLiteral("倍速"));
    speedLabel->setObjectName("speed");
    m_speed = new QComboBox;
    m_speed->addItem(QStringLiteral("1×"), 1);
    m_speed->addItem(QStringLiteral("2×"), 2);
    m_speed->addItem(QStringLiteral("4×"), 4);
    m_speed->addItem(QStringLiteral("8×"), 8);
    m_speed->setCurrentIndex(1);

    bar->addWidget(btnOut);
    bar->addWidget(btnIn);
    bar->addWidget(btnFit);
    bar->addWidget(m_playButton);
    bar->addWidget(speedLabel);
    bar->addWidget(m_speed);
    root->addLayout(bar);

    m_timeline = new TimelineWidget(this);
    m_timeline->setFixedHeight(96);
    root->addWidget(m_timeline);

    m_status = new QLabel(this);
    m_status->setObjectName("status");
    root->addWidget(m_status);

    m_timeline->setDomain(m_dayBegin, m_dayEnd);
    m_timeline->setSegments(demo::mockDay(m_dayBegin));
    m_timeline->setPosition(m_pos);
    // 视窗 6 小时，中心正好是播放头；中线初始也落在播放头上（标签会变绿）。
    m_timeline->setView(m_pos - 3LL * 3600 * 1000, 6LL * 3600 * 1000);

    connect(m_timeline, &TimelineWidget::viewChanged, this, [this](qint64, qint64) { refreshStatus(); });
    connect(m_timeline, &TimelineWidget::seekRequested, this, [this](qint64 ms) {
        m_pos = ms;
        m_timeline->setPosition(m_pos);
        refreshStatus();
    });

    connect(btnOut, &QPushButton::clicked, m_timeline, &TimelineWidget::zoomOut);
    connect(btnIn, &QPushButton::clicked, m_timeline, &TimelineWidget::zoomIn);
    connect(btnFit, &QPushButton::clicked, m_timeline, &TimelineWidget::zoomToFit);
    connect(m_playButton, &QPushButton::clicked, this, [this]() {
        m_playing = !m_playing;
        m_playButton->setText(m_playing ? QStringLiteral("暂停") : QStringLiteral("播放"));
    });

    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(50);
    connect(m_playTimer, &QTimer::timeout, this, [this]() { advancePlayback(); });
}

void MainWindow::startPlayback() {
    m_playTimer->start();
}

void MainWindow::advancePlayback() {
    // 50ms 一次 tick，每次前进 50*speed 毫秒。
    // 没有动画泵：这里 setPosition 之后播放头立即跳过去，不会平滑；
    // 50ms 只是让“跳”小一点，不是补间。
    if (!m_playing) return;
    m_pos += 50 * m_speed->currentData().toInt();
    if (m_pos >= m_dayEnd) m_pos = m_dayBegin + 60000;   // 到当天末尾就回到 00:01
    m_timeline->setPosition(m_pos);
}

void MainWindow::refreshStatus() {
    // 只汇总“视窗范围”；播放头的绝对时间由时间轴内部状态行绘制。
    // 视窗跨度由控件给出（msPerPx*width），这里不做任何时间换算。
    const QString view = QStringLiteral("视窗 %1 ~ %2（%3）")
                             .arg(demo::clockText(m_timeline->viewBegin()),
                                  demo::clockText(m_timeline->viewBegin() + m_timeline->viewSpan()),
                                  demo::spanText(m_timeline->viewSpan()));
    m_status->setText(view);
}

bool MainWindow::saveShot(const QString& path) {
    // 截图模式：先 show + activate，让布局/子控件拿到真实 width；
    // 再给 time axis 发一个合成 MouseMove（x=66%, y=50 在录像带内），
    // 让截图带上十字线和气泡；最后把整个窗口 render 到 QPixmap，避免依赖窗口截屏 API。
    resize(1120, 196);
    ensurePolished();
    show();
    if (QLayout* l = layout()) l->activate();
    QApplication::processEvents();

    if (m_timeline->width() > 10) {
        // 造一个鼠标悬停，让截图里带上十字线和气泡
        QMouseEvent me(QEvent::MouseMove, QPointF(m_timeline->width() * 0.66, 50),
                       Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(m_timeline, &me);
    }
    refreshStatus();

    QPixmap pm(size());
    pm.fill(QColor("#0b1017"));
    render(&pm);
    return pm.save(path);
}

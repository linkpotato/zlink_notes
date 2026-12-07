#include "MainWindow.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QCursor>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "HoverWatcher.h"
#include "MonitorTile.h"
#include "SdkPlayer.h"

namespace {
const char* kBtnStyle =
    "QPushButton { background:#111b26; border:1px solid #23303e; border-radius:4px;"
    "              color:#9fb2c4; padding:4px 10px; }"
    "QPushButton:hover { background:#172433; }"
    "QPushButton:checked { background:#1c3a5e; border-color:#2f81f7; color:#cfe3ff; }";
}

MainWindow::MainWindow(SdkPlayer* player, QWidget* parent)
    : QWidget(parent), m_sdkPlayer(player) {
    setWindowTitle(QStringLiteral("监控分屏 · 布局 + 容器 + 标题 + 悬停按钮 + SDK 代理"));
    resize(1100, 680);
    setMinimumSize(820, 520);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(11, 16, 23));
    setPalette(pal);
    setAutoFillBackground(true);

    buildUi();
    applyLayout();

    // 悬浮检测：不挂在任何控件上
    m_hoverWatcher = new HoverWatcher(this);
    connect(m_hoverWatcher, &HoverWatcher::cursorMoved, this, &MainWindow::onCursorMoved);
    m_hoverWatcher->start();

    m_statusTimer = new QTimer(this);
    m_statusTimer->setInterval(400);   // 刷新状态栏（文案由 SdkPlayer 实现提供）
    connect(m_statusTimer, &QTimer::timeout, this, &MainWindow::refreshStatus);
    m_statusTimer->start();

    // 默认开启：一启动就能看到“代理在直绘”
    m_proxySwitch->setChecked(true);
    refreshStatus();
}

MainWindow::~MainWindow() {
    // ★ 顺序很关键：先摘掉全局钩子 / 归还所有 HWND，再让子控件随父析构。
    //   否则控件销毁过程中，原生消息还会打到已失效的过滤器对象、
    //   或被代理换过的窗口过程上 —— 访问冲突（读 0xFFFFFFFFFFFFFFFF）就来自这类悬空。
    if (m_sdkPlayer)
        m_sdkPlayer->stopAll();
    if (m_hoverWatcher)
        m_hoverWatcher->stop();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    // 点窗口右上角 X：同样先把 HWND 归还给 Qt 再关
    m_sdkPlayer->stopAll();
    m_hoverWatcher->stop();
    QWidget::closeEvent(event);
}

void MainWindow::buildUi() {
    // ── 顶栏 ──────────────────────────────────────────────
    QWidget* topBar = new QWidget(this);
    topBar->setFixedHeight(48);

    QHBoxLayout* topBarLayout = new QHBoxLayout(topBar);
    topBarLayout->setContentsMargins(14, 0, 14, 0);
    topBarLayout->setSpacing(8);

    QLabel* appTitle = new QLabel(QStringLiteral("监控分屏 · 1 / 2 / 4"), topBar);
    QFont tf = appTitle->font();
    tf.setPixelSize(14);
    tf.setBold(true);
    appTitle->setFont(tf);
    appTitle->setStyleSheet(QStringLiteral("color:#e6edf3;"));
    topBarLayout->addWidget(appTitle);
    topBarLayout->addSpacing(10);

    m_btnSplit1 = new QPushButton(QStringLiteral("1 路"), topBar);
    m_btnSplit2 = new QPushButton(QStringLiteral("2 路"), topBar);
    m_btnSplit4 = new QPushButton(QStringLiteral("4 路"), topBar);
    for (QPushButton* b : { m_btnSplit1, m_btnSplit2, m_btnSplit4 }) {
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(QString::fromLatin1(kBtnStyle));
        topBarLayout->addWidget(b);
    }
    m_btnSplit4->setChecked(true);

    connect(m_btnSplit1, &QPushButton::clicked, this, [this]() { m_split = 1; applyLayout(); });
    connect(m_btnSplit2, &QPushButton::clicked, this, [this]() { m_split = 2; applyLayout(); });
    connect(m_btnSplit4, &QPushButton::clicked, this, [this]() { m_split = 4; applyLayout(); });

    topBarLayout->addSpacing(6);

    // 真实代理开关：勾上 = 通过 SdkPlayer 接管 4 个画面 HWND
    m_proxySwitch = new QCheckBox(QStringLiteral("SDK 代理（GDI 直绘 + 吞鼠标）"), topBar);
    m_proxySwitch->setCursor(Qt::PointingHandCursor);
    m_proxySwitch->setStyleSheet(QStringLiteral("QCheckBox { color:#9fb2c4; }"));
    topBarLayout->addWidget(m_proxySwitch);
    connect(m_proxySwitch, &QCheckBox::toggled, this, &MainWindow::onProxyToggled);

    topBarLayout->addStretch(1);

    m_proxyStatus = new QLabel(topBar);
    m_proxyStatus->setStyleSheet(QStringLiteral("color:#5c7085; font-size:11px;"));
    topBarLayout->addWidget(m_proxyStatus);

    // ── 网格 ──────────────────────────────────────────────
    QWidget* gridHost = new QWidget(this);
    m_gridLayout = new QGridLayout(gridHost);
    m_gridLayout->setContentsMargins(10, 6, 10, 10);
    m_gridLayout->setSpacing(8);

    for (int i = 0; i < 4; ++i) {
        MonitorTile* tile = new MonitorTile(i, gridHost);
        tile->setChannel(QStringLiteral("CH%1").arg(i + 1, 2, 10, QLatin1Char('0')),
                         QStringLiteral("通道 %1").arg(i + 1));
        connect(tile, &MonitorTile::activated, this, &MainWindow::setActive);
        connect(tile, &MonitorTile::closeRequested, this, &MainWindow::onTileClose);
        connect(tile, &MonitorTile::openRequested, this, &MainWindow::onTileOpen);
        m_tiles << tile;
    }

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(topBar);
    rootLayout->addWidget(gridHost, 1);
}

void MainWindow::applyLayout() {
    // 只摘布局项，不删控件
    while (QLayoutItem* item = m_gridLayout->takeAt(0))
        delete item;

    for (MonitorTile* t : m_tiles) {
        t->hide();
        t->setHovered(false);       // 隐藏时把悬浮条收起来，避免残留
    }

    if (m_split == 1) {
        m_gridLayout->addWidget(m_tiles[m_activeSlot], 0, 0);
        m_tiles[m_activeSlot]->show();
    } else if (m_split == 2) {
        for (int i = 0; i < 2; ++i) {
            m_gridLayout->addWidget(m_tiles[i], 0, i);
            m_tiles[i]->show();
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            m_gridLayout->addWidget(m_tiles[i], i / 2, i % 2);
            m_tiles[i]->show();
        }
    }

    // 每轮都要重设 stretch：不设会挤在左上角，残留会让列宽变歪
    m_gridLayout->setColumnStretch(0, 1);
    m_gridLayout->setColumnStretch(1, m_split == 1 ? 0 : 1);
    m_gridLayout->setRowStretch(0, 1);
    m_gridLayout->setRowStretch(1, m_split == 4 ? 1 : 0);

    m_btnSplit1->setChecked(m_split == 1);
    m_btnSplit2->setChecked(m_split == 2);
    m_btnSplit4->setChecked(m_split == 4);

    // 控件被移动了但鼠标没动 → 不会有新的鼠标消息，必须手动重算一次
    if (m_hoverWatcher)
        onCursorMoved(QCursor::pos());
}

void MainWindow::setActive(int slot) {
    m_activeSlot = slot;
    for (MonitorTile* t : m_tiles)
        t->setActive(t->isVisible() && t->slot() == slot);
}

void MainWindow::onCursorMoved(const QPoint& pos) {
    // 命中判定用几何算，不依赖任何控件的鼠标事件
    for (MonitorTile* t : m_tiles) {
        if (!t->isVisible())
            continue;
        const bool inside = t->contentHoverRect().contains(pos);
        t->setHovered(inside);
    }
}

void MainWindow::onTileClose(int slot) {
    if (slot < 0 || slot >= m_tiles.size())
        return;

    // ★ 延迟到当前事件处理完再改窗口显隐：
    //   clicked() 还在栈上时隐藏视频原生窗 / 重排悬浮条（原生子窗口），
    //   会踩到 Qt 的事件分发内部状态。singleShot(0, this, ...) 等于
    //   "下个事件循环再执行"，且 this 销毁时自动取消。
    QTimer::singleShot(0, this, [this, slot]() {
        if (slot >= 0 && slot < m_tiles.size())
            m_tiles[slot]->setOpen(false);
    });
}

void MainWindow::onTileOpen(int slot) {
    if (slot < 0 || slot >= m_tiles.size())
        return;

    QTimer::singleShot(0, this, [this, slot]() {
        if (slot >= 0 && slot < m_tiles.size()) {
            m_tiles[slot]->setOpen(true);
            setActive(slot);
        }
    });
}

void MainWindow::onProxyToggled(bool on) {
    // 以【单个视频子窗口】为最小单元逐路启停（真机 = 每路一次 realplay/stop）
    for (MonitorTile* t : m_tiles) {
        if (on)
            m_sdkPlayer->startPlay(t->videoHwnd(), t->channelId());
        else
            m_sdkPlayer->stopPlay(t->videoHwnd());
        t->setProxied(on);
    }

    refreshStatus();
}

void MainWindow::refreshStatus() {
    if (!m_proxyStatus || !m_proxySwitch)
        return;

    if (m_proxySwitch->isChecked()) {
        m_proxyStatus->setText(m_sdkPlayer->statusText());
        m_proxyStatus->setStyleSheet(QStringLiteral("color:#7ee787; font-size:11px;"));
    } else {
        m_proxyStatus->setText(QStringLiteral("代理已关 · 画面区显示“未接代理”占位"));
        m_proxyStatus->setStyleSheet(QStringLiteral("color:#5c7085; font-size:11px;"));
    }
}

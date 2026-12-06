#include "MainWindow.h"

#include <QCursor>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

#include "HoverWatcher.h"
#include "MonitorTile.h"

namespace {
const char* kBtnStyle =
    "QPushButton { background:#111b26; border:1px solid #23303e; border-radius:4px;"
    "              color:#9fb2c4; padding:4px 10px; }"
    "QPushButton:hover { background:#172433; }"
    "QPushButton:checked { background:#1c3a5e; border-color:#2f81f7; color:#cfe3ff; }";
}

MainWindow::MainWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("监控分屏 · 布局 + 容器 + 标题 + 悬停按钮"));
    resize(1100, 680);
    setMinimumSize(820, 520);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(11, 16, 23));
    setPalette(pal);
    setAutoFillBackground(true);

    buildUi();
    applyLayout();

    // 悬浮检测：不挂在任何控件上
    m_watcher = new HoverWatcher(this);
    connect(m_watcher, &HoverWatcher::cursorMoved, this, &MainWindow::onCursorMoved);
    m_watcher->start();
}

void MainWindow::buildUi() {
    // ── 顶栏 ──────────────────────────────────────────────
    QWidget* top = new QWidget(this);
    top->setFixedHeight(48);

    QHBoxLayout* topLay = new QHBoxLayout(top);
    topLay->setContentsMargins(14, 0, 14, 0);
    topLay->setSpacing(8);

    QLabel* title = new QLabel(QStringLiteral("监控分屏 · 1 / 2 / 4"), top);
    QFont tf = title->font();
    tf.setPixelSize(14);
    tf.setBold(true);
    title->setFont(tf);
    title->setStyleSheet(QStringLiteral("color:#e6edf3;"));
    topLay->addWidget(title);
    topLay->addSpacing(10);

    m_btn1 = new QPushButton(QStringLiteral("1 路"), top);
    m_btn2 = new QPushButton(QStringLiteral("2 路"), top);
    m_btn4 = new QPushButton(QStringLiteral("4 路"), top);
    for (QPushButton* b : { m_btn1, m_btn2, m_btn4 }) {
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setStyleSheet(QString::fromLatin1(kBtnStyle));
        topLay->addWidget(b);
    }
    m_btn4->setChecked(true);

    connect(m_btn1, &QPushButton::clicked, this, [this]() { m_split = 1; applyLayout(); });
    connect(m_btn2, &QPushButton::clicked, this, [this]() { m_split = 2; applyLayout(); });
    connect(m_btn4, &QPushButton::clicked, this, [this]() { m_split = 4; applyLayout(); });

    topLay->addStretch(1);

    QLabel* hint = new QLabel(QStringLiteral("鼠标移进画面 → 右上角浮出「关闭」"), top);
    hint->setStyleSheet(QStringLiteral("color:#5c7085; font-size:11px;"));
    topLay->addWidget(hint);

    // ── 网格 ──────────────────────────────────────────────
    QWidget* gridHost = new QWidget(this);
    m_grid = new QGridLayout(gridHost);
    m_grid->setContentsMargins(10, 6, 10, 10);
    m_grid->setSpacing(8);

    for (int i = 0; i < 4; ++i) {
        MonitorTile* tile = new MonitorTile(i, gridHost);
        tile->setChannel(QStringLiteral("CH%1").arg(i + 1, 2, 10, QLatin1Char('0')),
                         QStringLiteral("通道 %1").arg(i + 1));
        connect(tile, &MonitorTile::activated, this, &MainWindow::setActive);
        connect(tile, &MonitorTile::closeRequested, this, &MainWindow::onTileClose);
        connect(tile, &MonitorTile::openRequested, this, &MainWindow::onTileOpen);
        m_tiles << tile;
    }

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(top);
    root->addWidget(gridHost, 1);
}

void MainWindow::applyLayout() {
    // 只摘布局项，不删控件
    while (QLayoutItem* item = m_grid->takeAt(0))
        delete item;

    for (MonitorTile* t : m_tiles) {
        t->hide();
        t->setHovered(false);       // 隐藏时把悬浮条收起来，避免残留
    }

    if (m_split == 1) {
        m_grid->addWidget(m_tiles[m_active], 0, 0);
        m_tiles[m_active]->show();
    } else if (m_split == 2) {
        for (int i = 0; i < 2; ++i) {
            m_grid->addWidget(m_tiles[i], 0, i);
            m_tiles[i]->show();
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            m_grid->addWidget(m_tiles[i], i / 2, i % 2);
            m_tiles[i]->show();
        }
    }

    // 每轮都要重设 stretch：不设会挤在左上角，残留会让列宽变歪
    m_grid->setColumnStretch(0, 1);
    m_grid->setColumnStretch(1, m_split == 1 ? 0 : 1);
    m_grid->setRowStretch(0, 1);
    m_grid->setRowStretch(1, m_split == 4 ? 1 : 0);

    m_btn1->setChecked(m_split == 1);
    m_btn2->setChecked(m_split == 2);
    m_btn4->setChecked(m_split == 4);

    // 控件被移动了但鼠标没动 → 不会有新的鼠标消息，必须手动重算一次
    if (m_watcher)
        onCursorMoved(QCursor::pos());
}

void MainWindow::setActive(int slot) {
    m_active = slot;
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
    m_tiles[slot]->setOpen(false);
}

void MainWindow::onTileOpen(int slot) {
    if (slot < 0 || slot >= m_tiles.size())
        return;
    m_tiles[slot]->setOpen(true);
    setActive(slot);
}

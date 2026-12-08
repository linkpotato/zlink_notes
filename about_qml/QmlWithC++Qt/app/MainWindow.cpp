#include "MainWindow.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QQmlContext>
#include <QQuickWidget>
#include <QVBoxLayout>

#include "TreeController.h"

namespace {
const char* kBtnStyle =
    "QPushButton { background:#111b26; border:1px solid #23303e; border-radius:4px;"
    "              color:#9fb2c4; padding:5px 10px; }"
    "QPushButton:hover { background:#172433; }";

const char* kLineStyle =
    "QLineEdit { background:#0a121a; border:1px solid #23303e; border-radius:4px;"
    "            color:#c9d6e3; padding:5px 8px; }";
}

MainWindow::MainWindow(QWidget* parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("QML 树接入 C++ Widgets · 数据交互 + 动作交互"));
    resize(1080, 700);
    setMinimumSize(900, 560);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(11, 16, 23));
    setPalette(pal);
    setAutoFillBackground(true);

    m_controller = new TreeController(this);
    buildUi();

    // ── 数据交互的入口：C++ 对象注入 QML 上下文 ──────────────
    //   QML 里直接 controller.toggle(id) / controller.model
    m_quick->rootContext()->setContextProperty(QStringLiteral("controller"), m_controller);
    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/Tree.qml")));

    // ── 动作交互的出口：QML 上报 → C++ 面板 ──────────────────
    connect(m_controller, &TreeController::activated, this, &MainWindow::onActivated);
    connect(m_controller, &TreeController::treeChanged, this, &MainWindow::refreshStats);
    refreshStats();
}

void MainWindow::buildUi() {
    // ── 左：QML 树 ─────────────────────────────────────────
    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setFixedWidth(380);
    m_quick->setStyleSheet(QStringLiteral("background:#0c141d;"));

    // ── 右：C++ 面板 ───────────────────────────────────────
    QWidget* panel = new QWidget(this);

    QLabel* title = new QLabel(QStringLiteral("C++ 侧面板（与 QML 树双向交互）"), panel);
    QFont tf = title->font();
    tf.setPixelSize(14);
    tf.setBold(true);
    title->setFont(tf);
    title->setStyleSheet(QStringLiteral("color:#e6edf3;"));

    m_selectedId = new QLabel(panel);
    m_selectedId->setStyleSheet(QStringLiteral("color:#7ee787; font-size:13px;"));
    m_selectedPath = new QLabel(panel);
    m_selectedPath->setStyleSheet(QStringLiteral("color:#c9d6e3; font-size:13px;"));
    m_stats = new QLabel(panel);
    m_stats->setStyleSheet(QStringLiteral("color:#5c7085; font-size:11px;"));

    // 重命名行
    QWidget* renameRow = new QWidget(panel);
    QHBoxLayout* renameLay = new QHBoxLayout(renameRow);
    renameLay->setContentsMargins(0, 0, 0, 0);
    renameLay->setSpacing(6);
    m_renameEdit = new QLineEdit(renameRow);
    m_renameEdit->setPlaceholderText(QStringLiteral("新名字（对选中节点生效）"));
    m_renameEdit->setStyleSheet(QString::fromLatin1(kLineStyle));
    QPushButton* renameBtn = new QPushButton(QStringLiteral("重命名选中"), renameRow);
    renameBtn->setStyleSheet(QString::fromLatin1(kBtnStyle));
    renameBtn->setCursor(Qt::PointingHandCursor);
    renameLay->addWidget(m_renameEdit, 1);
    renameLay->addWidget(renameBtn);
    connect(renameBtn, &QPushButton::clicked, this, [this]() {
        m_controller->renameSelected(m_renameEdit->text());
        m_renameEdit->clear();
    });

    // 动作按钮行
    QWidget* btnRow = new QWidget(panel);
    QHBoxLayout* btnLay = new QHBoxLayout(btnRow);
    btnLay->setContentsMargins(0, 0, 0, 0);
    btnLay->setSpacing(6);

    QPushButton* expandBtn = new QPushButton(QStringLiteral("展开全部"), btnRow);
    QPushButton* collapseBtn = new QPushButton(QStringLiteral("折叠全部"), btnRow);
    QPushButton* addBtn = new QPushButton(QStringLiteral("添加子节点"), btnRow);
    QPushButton* delBtn = new QPushButton(QStringLiteral("删除选中"), btnRow);
    QPushButton* pickBtn = new QPushButton(QStringLiteral("C++ 选中「通道 01」"), btnRow);

    for (QPushButton* b : { expandBtn, collapseBtn, addBtn, delBtn, pickBtn }) {
        b->setStyleSheet(QString::fromLatin1(kBtnStyle));
        b->setCursor(Qt::PointingHandCursor);
        btnLay->addWidget(b);
    }

    connect(expandBtn, &QPushButton::clicked, m_controller, &TreeController::expandAll);
    connect(collapseBtn, &QPushButton::clicked, m_controller, &TreeController::collapseAll);
    connect(addBtn, &QPushButton::clicked, this, [this]() {
        m_controller->addChildTo(m_controller->selectedId());   // 未选中则加到根
    });
    connect(delBtn, &QPushButton::clicked, m_controller, &TreeController::removeSelected);
    connect(pickBtn, &QPushButton::clicked, this, [this]() {
        // C++ 反向驱动 QML：直接 activate(id)，QML 高亮跟着走
        m_controller->activate(QStringLiteral("gate-c1"));
    });

    QLabel* hint = new QLabel(panel);
    hint->setWordWrap(true);
    hint->setStyleSheet(QStringLiteral("color:#5c7085; font-size:11px;"));
    hint->setText(QStringLiteral(
        "数据流：C++（源数据 → 拍平 → TreeModel）→ QML（ListView 渲染）。\n"
        "动作流：QML 点击 → controller.toggle/activate（Q_INVOKABLE）→ C++ 改状态重拍平；\n"
        "          C++ 按钮 → expandAll/activate/增删改 → QML 自动刷新。"));

    QVBoxLayout* panelLay = new QVBoxLayout(panel);
    panelLay->setContentsMargins(16, 12, 16, 12);
    panelLay->setSpacing(10);
    panelLay->addWidget(title);
    panelLay->addWidget(m_selectedId);
    panelLay->addWidget(m_selectedPath);
    panelLay->addWidget(m_stats);
    panelLay->addSpacing(6);
    panelLay->addWidget(renameRow);
    panelLay->addWidget(btnRow);
    panelLay->addSpacing(8);
    panelLay->addWidget(hint);
    panelLay->addStretch(1);

    QHBoxLayout* root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(m_quick);
    root->addWidget(panel, 1);
}

void MainWindow::onActivated(const QString& id, const QString& path) {
    m_selectedId->setText(QStringLiteral("选中 id：%1").arg(id));
    m_selectedPath->setText(QStringLiteral("路径：%1").arg(path));
}

void MainWindow::refreshStats() {
    m_stats->setText(QStringLiteral("可见行 %1 · 节点总数 %2")
                         .arg(m_controller->visibleRows())
                         .arg(m_controller->totalNodes()));
}

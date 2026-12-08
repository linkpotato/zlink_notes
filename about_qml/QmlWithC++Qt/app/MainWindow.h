#pragma once

#include <QWidget>

class QLabel;
class QLineEdit;
class QQuickWidget;
class TreeController;

// 主窗口：
//   左 = QQuickWidget 挂 QML 树（Tree.qml，模型来自 C++ TreeController）
//   右 = 纯 C++ 面板：展示 QML 上报的选中信息，并用按钮反向驱动 QML 树
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onActivated(const QString& id, const QString& path);
    void refreshStats();

private:
    void buildUi();

    TreeController* m_controller = nullptr;
    QQuickWidget* m_quick = nullptr;
    QLabel* m_selectedId = nullptr;
    QLabel* m_selectedPath = nullptr;
    QLabel* m_stats = nullptr;
    QLineEdit* m_renameEdit = nullptr;
};

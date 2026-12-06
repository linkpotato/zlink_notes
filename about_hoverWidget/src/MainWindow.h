#pragma once

#include <QVector>
#include <QWidget>

class QGridLayout;
class QPushButton;
class HoverWatcher;
class MonitorTile;

// 主窗口：顶栏（1/2/4）+ 分屏网格 + 悬浮检测接线。
//
// 4 个格子是"名额池"：一次建好，切分屏只 takeAt / addWidget / show-hide。
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onCursorMoved(const QPoint& pos);
    void onTileClose(int slot);
    void onTileOpen(int slot);

private:
    void buildUi();
    void applyLayout();
    void setActive(int slot);

    QGridLayout* m_grid = nullptr;
    QVector<MonitorTile*> m_tiles;
    QPushButton* m_btn1 = nullptr;
    QPushButton* m_btn2 = nullptr;
    QPushButton* m_btn4 = nullptr;
    HoverWatcher* m_watcher = nullptr;

    int m_split = 4;
    int m_active = 0;
};

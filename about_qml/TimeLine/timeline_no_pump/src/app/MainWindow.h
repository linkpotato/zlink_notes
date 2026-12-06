#pragma once

#include <QString>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QTimer;
class TimelineWidget;

// demo 的窗口业务：工具栏 + 播放定时器 + 状态行 + 截图模式。
// 时间轴本身的交互/绘制都在 TimelineWidget，这里不做任何时间计算。
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    void startPlayback();                 // 正常运行时调用；截图模式不启动，保证画面确定
    bool saveShot(const QString& path);   // --shot：离屏渲染一张 PNG

private:
    void buildUi();
    void refreshStatus();
    void advancePlayback();

    TimelineWidget* m_timeline = nullptr;
    QLabel* m_status = nullptr;
    QPushButton* m_playButton = nullptr;
    QComboBox* m_speed = nullptr;
    QTimer* m_playTimer = nullptr;

    bool m_playing = true;
    qint64 m_pos = 0;
    qint64 m_dayBegin = 0;
    qint64 m_dayEnd = 0;
};

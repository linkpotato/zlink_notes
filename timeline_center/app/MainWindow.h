#pragma once

#include <QString>
#include <QWidget>

class QLabel;
class QProgressBar;
class QTimer;
class CenterTimeline;
class PlaybackControlBar;

// 中点固定时间轴的 demo 窗口：
//   C++：时间轴 + QProgressBar + 回放/实时定时器
//   控制区：PlaybackControlBar（自包含 QML 图标按钮条）
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    bool saveShot(const QString& path);

private:
    void buildUi();
    void refreshStatus();
    void updateProgress();
    void onModeChanged();
    void tick();

    qint64 minCenter() const;
    qint64 maxCenter() const;

    CenterTimeline* m_timeline = nullptr;
    QLabel* m_status = nullptr;
    QProgressBar* m_progress = nullptr;
    PlaybackControlBar* m_control = nullptr;
    QTimer* m_playTimer = nullptr;

    qint64 m_dayBegin = 0;
    qint64 m_dayEnd = 0;
};

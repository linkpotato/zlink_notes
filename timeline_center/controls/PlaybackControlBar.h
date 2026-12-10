#pragma once

#include <QString>
#include <QWidget>

class QQuickWidget;
class PlayerController;

// 底部回放控制区：自包含组件。
//   内部持有 QQuickWidget + PlayerController + QML 资源；
//   对外只暴露 mode / zoomText / timeText 和几个信号。
class PlaybackControlBar : public QWidget {
    Q_OBJECT
public:
    explicit PlaybackControlBar(QWidget* parent = nullptr);

    int mode() const;                      // 0 空闲 / 1 回放 / 2 实时
    void setMode(int mode);

    QString zoomText() const;
    void setZoomText(const QString& text);

    QString timeText() const;
    void setTimeText(const QString& text);

signals:
    void modeChanged();
    void stepRequested(qint64 deltaMs);
    void zoomStepRequested(int deltaLevel);

private:
    PlayerController* m_controller = nullptr;
    QQuickWidget* m_quick = nullptr;
};

#pragma once

#include <QObject>
#include <QString>

// QML ↔ C++ 回放控制桥。
//   mode: 0 空闲 / 1 回放 / 2 实时
//   QML 只调 Q_INVOKABLE，真正的定时推进/时间轴更新在 MainWindow。
class PlayerController : public QObject {
    Q_OBJECT
    Q_PROPERTY(int mode READ mode NOTIFY modeChanged)
    Q_PROPERTY(QString zoomText READ zoomText NOTIFY zoomTextChanged)
    Q_PROPERTY(QString timeText READ timeText NOTIFY timeTextChanged)
public:
    enum Mode {
        Idle = 0,
        Playback = 1,
        Live = 2
    };

    explicit PlayerController(QObject* parent = nullptr);

    int mode() const { return m_mode; }
    QString zoomText() const { return m_zoomText; }
    QString timeText() const { return m_timeText; }

    // 模式：点击后状态切换（一个按钮在“开始/结束”之间来回切）
    Q_INVOKABLE void togglePlayback();
    Q_INVOKABLE void toggleLive();

    // 单帧 / 10 秒
    Q_INVOKABLE void frameBack();
    Q_INVOKABLE void frameForward();
    Q_INVOKABLE void tenSecondsBack();
    Q_INVOKABLE void tenSecondsForward();

    // 缩放
    Q_INVOKABLE void zoomOut();
    Q_INVOKABLE void zoomIn();

    void setMode(int mode);
    void setZoomText(const QString& text);
    void setTimeText(const QString& text);

signals:
    void modeChanged();
    void zoomTextChanged();
    void timeTextChanged();

    void stepRequested(qint64 deltaMs);
    void zoomStepRequested(int deltaLevel);

private:
    int m_mode = Idle;
    QString m_zoomText;
    QString m_timeText;
};

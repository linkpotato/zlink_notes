#pragma once

#include <QString>
#include <QWidget>

class QLabel;
class QTimer;
class VideoWindow;
class HoverBar;

// 内容容器：视频区 + 空闲占位 + 悬浮按钮条。
//
// 它仍然不知道标题栏存在（自己的 (0,0) 就是内容区左上角），
// 只多了两件事：里面装的是原生视频窗，以及鼠标移进来要浮出按钮。
class MonitorContent : public QWidget {
    Q_OBJECT
public:
    explicit MonitorContent(QWidget* parent = nullptr);

    void setChannel(const QString& id, const QString& name);
    void setOpen(bool open);
    bool isOpen() const { return m_open; }

    // 把视频窗的 HWND 交给代理（SDK）
    WId videoHwnd() const;
    void setProxied(bool on);

    // 命中区域（屏幕坐标）：整块内容区；悬浮条也在里面，所以不用做并集
    QRect hoverRectGlobal() const;

    void setHovered(bool on);
    bool hovered() const { return m_hovered; }

signals:
    void closeRequested();
    void openRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void layoutChildren();
    QRect videoRect() const;      // 16:9 居中，多余留黑
    QRect barRect() const;
    void showBar(bool on);

    VideoWindow* m_videoHost = nullptr;
    QLabel* m_emptyHint = nullptr;
    HoverBar* m_hoverBar = nullptr;
    QTimer* m_showTimer = nullptr;
    QTimer* m_hideTimer = nullptr;

    bool m_open = true;
    bool m_hovered = false;
};

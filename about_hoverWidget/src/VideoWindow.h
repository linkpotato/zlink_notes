#pragma once

#include <QWidget>

// 视频区域：内容区里的一个**原生子窗口**（有独立 HWND）。
// 真机上这块就是交给 SDK 的 realplay(hwnd)，画面由 SDK 画；
// 这里只画一个占位图，方便看到"视频区在哪"。
//
// 注意：一旦它是原生窗口，鼠标移进去时事件被它自己吃掉，
// 父控件收不到 enterEvent —— 所以悬浮按钮的检测要放到外面（见 HoverWatcher）。
class VideoWindow : public QWidget {
    Q_OBJECT
public:
    explicit VideoWindow(QWidget* parent = nullptr);

    void setChannel(const QString& id, const QString& name);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_id = QStringLiteral("CH--");
    QString m_name = QStringLiteral("未命名通道");
};

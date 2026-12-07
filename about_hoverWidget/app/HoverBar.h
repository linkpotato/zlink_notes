#pragma once

#include <QSize>
#include <QWidget>

class QPushButton;

// 悬浮按钮条：鼠标移进视频区后浮出来的那一条。
//
// 它**必须自己是原生窗口**（WA_NativeWindow）：
// 视频是原生子窗口，Qt 画的普通控件会被它整块盖住。
class HoverBar : public QWidget {
    Q_OBJECT
public:
    explicit HoverBar(QWidget* parent = nullptr);

    void setOpenMode(bool open);
    static QSize barSize();

signals:
    void closeClicked();
    void openClicked();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QPushButton* m_closeButton = nullptr;
    QPushButton* m_openButton = nullptr;
    // 注意：初始值必须是 false —— 构造函数里的 setOpenMode(true) 带幂等守卫，
    // 初始值若也是 true 会直接 early-return，「打开」按钮就不会被隐藏（两按钮共存）。
    bool m_openMode = false;
};

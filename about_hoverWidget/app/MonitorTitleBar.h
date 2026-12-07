#pragma once

#include <QString>
#include <QWidget>

// 标题栏：一个**独立的小控件**，只知道自己要画什么。
// 它不知道内容区存在，也不需要知道——高度靠 setFixedHeight 钉死即可。
//
// 这里用自绘而不是 QLabel + QSS：标题栏只有 4 个元素（点/名字/编号/分割线），
// 一次 paintEvent 就够，省掉 3~4 个控件和一套样式表。
class MonitorTitleBar : public QWidget {
    Q_OBJECT
public:
    explicit MonitorTitleBar(QWidget* parent = nullptr);

    void setChannel(const QString& id, const QString& name);
    void setActive(bool on);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_channelId;
    QString m_channelName;
    bool m_active = false;
};

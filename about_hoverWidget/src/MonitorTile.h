#pragma once

#include <QString>
#include <QWidget>

class MonitorTitleBar;
class MonitorContent;

// 单路格子 = 标题栏 + 内容区，用 QVBoxLayout 组合。
// 事件/状态都往里转发，自己不持有业务数据。
class MonitorTile : public QWidget {
    Q_OBJECT
public:
    explicit MonitorTile(int slot, QWidget* parent = nullptr);

    void setChannel(const QString& id, const QString& name);
    void setActive(bool on);
    int slot() const { return m_slot; }

    void setOpen(bool open);
    QRect contentHoverRect() const;
    void setHovered(bool on);

signals:
    void activated(int slot);
    void closeRequested(int slot);
    void openRequested(int slot);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    int m_slot = 0;
    bool m_active = false;
    MonitorTitleBar* m_title = nullptr;
    MonitorContent* m_content = nullptr;
};

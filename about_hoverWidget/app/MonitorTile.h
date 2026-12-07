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

    // ── 对外接口：上层（MainWindow）操作一格只走这些 ──────────
    //   setChannel()        标题栏 / 内容区一起更新
    //   setActive()         边框高亮
    //   setOpen()           打开/关闭这一路（视频 ↔ 空闲占位）
    //   setHovered()        是否显示悬浮条（由外部命中判定驱动）
    //   contentHoverRect()  命中区域（屏幕坐标）
    //   videoHwnd()         视频窗句柄（交给 SDK / 代理）
    //   setProxied()        代理接管状态透传
    //   channelId()/slot()  标识
    void setChannel(const QString& id, const QString& name);
    void setActive(bool on);
    int slot() const { return m_slot; }
    QString channelId() const { return m_channelId; }

    void setOpen(bool open);
    QRect contentHoverRect() const;
    void setHovered(bool on);

    WId videoHwnd() const;
    void setProxied(bool on);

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
    QString m_channelId;
    MonitorTitleBar* m_titleBar = nullptr;
    MonitorContent* m_contentArea = nullptr;
};

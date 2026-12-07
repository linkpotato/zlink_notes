#pragma once

#include <QVector>
#include <QWidget>

class QCheckBox;
class QCloseEvent;
class QGridLayout;
class QLabel;
class QPushButton;
class QTimer;
class HoverWatcher;
class MonitorTile;
class SdkPlayer;

// 主窗口：顶栏（1/2/4 + SDK 代理开关）+ 分屏网格 + 悬浮检测接线。
//
// 4 个格子是"名额池"：一次建好，切分屏只 takeAt / addWidget / show-hide。
// 视频渲染来源通过 SdkPlayer 接口注入：真机传 SdkRealPlayer，测试传 SdkProxyMock。
class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(SdkPlayer* player, QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onCursorMoved(const QPoint& pos);
    void onTileClose(int slot);
    void onTileOpen(int slot);
    void onProxyToggled(bool on);
    void refreshStatus();

private:
    void buildUi();
    void applyLayout();
    void setActive(int slot);

    QGridLayout* m_gridLayout = nullptr;
    QVector<MonitorTile*> m_tiles;
    QPushButton* m_btnSplit1 = nullptr;
    QPushButton* m_btnSplit2 = nullptr;
    QPushButton* m_btnSplit4 = nullptr;
    QCheckBox* m_proxySwitch = nullptr;
    QLabel* m_proxyStatus = nullptr;
    HoverWatcher* m_hoverWatcher = nullptr;
    SdkPlayer* m_sdkPlayer = nullptr;
    QTimer* m_statusTimer = nullptr;

    int m_split = 4;
    int m_activeSlot = 0;
};

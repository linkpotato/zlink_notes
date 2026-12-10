#include "PlaybackControlBar.h"

#include "PlayerController.h"
#include "SvgIconProvider.h"

#include <QColor>
#include <QQmlContext>
#include <QQuickWidget>
#include <QUrl>
#include <QVBoxLayout>

PlaybackControlBar::PlaybackControlBar(QWidget* parent)
    : QWidget(parent) {
    setFixedHeight(50);

    m_controller = new PlayerController(this);
    m_quick = new QQuickWidget(this);
    m_quick->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quick->setClearColor(QColor("#f6f8fa"));

    // 注册 image://icon 运行时 SVG 染色提供器（图标形状用名字，颜色用参数）。
    m_quick->engine()->addImageProvider(QStringLiteral("icon"), new SvgIconProvider);

    m_quick->rootContext()->setContextProperty(QStringLiteral("player"), m_controller);
    m_quick->setSource(QUrl(QStringLiteral("qrc:/qml/PlayerBar.qml")));

    QVBoxLayout* lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(m_quick);

    // 把 QML 动作转发成组件信号，MainWindow 只依赖这些信号。
    connect(m_controller, &PlayerController::modeChanged,
            this, &PlaybackControlBar::modeChanged);
    connect(m_controller, &PlayerController::stepRequested,
            this, &PlaybackControlBar::stepRequested);
    connect(m_controller, &PlayerController::zoomStepRequested,
            this, &PlaybackControlBar::zoomStepRequested);
}

int PlaybackControlBar::mode() const {
    return m_controller->mode();
}

void PlaybackControlBar::setMode(int mode) {
    m_controller->setMode(mode);
}

QString PlaybackControlBar::zoomText() const {
    return m_controller->zoomText();
}

void PlaybackControlBar::setZoomText(const QString& text) {
    m_controller->setZoomText(text);
}

QString PlaybackControlBar::timeText() const {
    return m_controller->timeText();
}

void PlaybackControlBar::setTimeText(const QString& text) {
    m_controller->setTimeText(text);
}

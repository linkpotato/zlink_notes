#include "HoverWatcher.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCursor>

#include <windows.h>

HoverWatcher::HoverWatcher(QObject* parent) : QObject(parent) {
    m_pollTimer.setInterval(200);
    connect(&m_pollTimer, &QTimer::timeout, this, [this]() {
        emit cursorMoved(QCursor::pos());
    });
}

void HoverWatcher::start() {
    qApp->installNativeEventFilter(this);
    m_pollTimer.start();
}

void HoverWatcher::stop() {
    m_pollTimer.stop();
    if (QCoreApplication::instance())
        QCoreApplication::instance()->removeNativeEventFilter(this);
}

bool HoverWatcher::nativeEventFilter(const QByteArray& eventType, void* message, long* result) {
    Q_UNUSED(result)

    if (eventType != QByteArrayLiteral("windows_dispatcher_MSG")
        && eventType != QByteArrayLiteral("windows_generic_MSG")) {
        return false;
    }

    MSG* msg = static_cast<MSG*>(message);
    if (msg->message == WM_MOUSEMOVE || msg->message == WM_MOUSELEAVE
        || msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONUP) {
        // 统一用 Qt 的坐标空间（msg->pt 是物理像素，控件几何是逻辑像素）
        emit cursorMoved(QCursor::pos());
    }

    return false;   // 不吞消息
}

#include <QAbstractItemModel>
#include <QApplication>

#include "MainWindow.h"

// QML 树接入 C++ Widgets：入口只做三件事
//   1. 创建 TreeController（C++ 持有源数据与全部逻辑）
//   2. MainWindow 里把 controller 注入 QQuickWidget 的根上下文
//   3. connect controller 的信号到 C++ 面板
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("tree-widgets-demo"));

    // ★ Qt 5.9 的坑：QAbstractItemModel* 不是内置元类型，
    //   不注册的话 QML 读不到 TreeController::model 属性 → 树是空的。
    //   报错形式：QMetaProperty::read: Unable to handle unregistered datatype
    qRegisterMetaType<QAbstractItemModel*>("QAbstractItemModel*");

    MainWindow w;
    w.show();

    return app.exec();
}

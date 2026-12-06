#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("layout-container-demo"));

    MainWindow w;
    w.show();

    return app.exec();
}

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QFont>
#include <QStringList>

#include "app/MainWindow.h"

int main(int argc, char** argv) {
    // 必须在 QApplication 之前：否则 Windows 125%/150% 缩放时整窗被位图拉伸，图标会发虚。
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication app(argc, argv);
    QFont f(QStringLiteral("Microsoft YaHei"));
    f.setPixelSize(12);
    app.setFont(f);
    qsrand(20251201u);

    MainWindow w;

    const QStringList args = app.arguments();
    const int shotIdx = args.indexOf(QStringLiteral("--shot"));
    if (shotIdx >= 0) {
        QString path = QStringLiteral("preview.png");
        if (shotIdx + 1 < args.size() && !args[shotIdx + 1].startsWith(QLatin1Char('-')))
            path = args[shotIdx + 1];
        if (!w.saveShot(path)) {
            qWarning("save screenshot failed: %s", qPrintable(path));
            return 2;
        }
        return 0;
    }

    w.show();
    return app.exec();
}

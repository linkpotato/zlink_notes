#include <QApplication>
#include <QDebug>
#include <QFont>
#include <QStringList>

#include "app/MainWindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QFont f(QStringLiteral("Microsoft YaHei"));
    f.setPixelSize(12);
    app.setFont(f);
    qsrand(20251201u);   // 固定种子：截图和文档对得上

    MainWindow w;

    // 无界面截图模式：--shot [path]，方便在没有桌面的环境里验收绘制效果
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
    w.startPlayback();
    return app.exec();
}

#include "DemoData.h"

#include <QDateTime>

namespace demo {

// 假数据刻意造得“不整齐”，方便验收吸附/缩放/空档：
//   - 从 06:00 开始，先空 5~44 分钟，再录 20~99 分钟，交替到当天结束；
//   - 类型分布约 60% 定时、30% 移动侦测、10% 告警（r=0..9）；
//   - 段用半开区间 [begin,end)，相邻段不重叠；随机种子在 main 里固定，
//     所以每次运行/截图的数据一致。
QVector<TimelineSegment> mockDay(qint64 dayBegin) {
    const qint64 dayEnd = dayBegin + 86400000LL;
    QVector<TimelineSegment> segs;
    qint64 t = dayBegin + 6LL * 3600 * 1000;   // 从 06:00 开始造
    while (t < dayEnd) {
        t += qint64(5 + qrand() % 40) * 60000LL;               // 空档 5~44 分钟
        const qint64 len = qint64(20 + qrand() % 80) * 60000LL; // 录像 20~99 分钟
        if (t + len > dayEnd) break;                            // 不跨出当天

        TimelineSegment s;
        s.beginMs = t;
        s.endMs = t + len;
        const int r = qrand() % 10;
        s.kind = (r < 6) ? 0 : (r < 9 ? 1 : 2);                // 定时 / 移动侦测 / 告警
        segs.append(s);
        t += len;
    }
    return segs;
}

// 状态行只显示时分秒；完整日期在播放头状态里。
QString clockText(qint64 ms) {
    return QDateTime::fromMSecsSinceEpoch(ms).toString("HH:mm:ss");
}

// 跨度文案：>=1 小时保留 1 位小数（6.0 小时），否则按分钟取整。
QString spanText(qint64 ms) {
    const double hours = double(ms) / 3600000.0;
    if (hours >= 1.0) return QStringLiteral("%1 小时").arg(hours, 0, 'f', 1);
    return QStringLiteral("%1 分钟").arg(double(ms) / 60000.0, 0, 'f', 0);
}

} // namespace demo

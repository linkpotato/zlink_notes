#include "DemoData.h"

#include <QDateTime>

namespace demo {

QVector<TimelineSegment> mockDay(qint64 dayBegin) {
    const qint64 dayEnd = dayBegin + 86400000LL;
    QVector<TimelineSegment> segs;
    qint64 t = dayBegin + 6LL * 3600 * 1000;
    while (t < dayEnd) {
        t += qint64(5 + qrand() % 40) * 60000LL;
        const qint64 len = qint64(20 + qrand() % 80) * 60000LL;
        if (t + len > dayEnd) break;

        TimelineSegment s;
        s.beginMs = t;
        s.endMs = t + len;
        const int r = qrand() % 10;
        s.kind = (r < 6) ? 0 : (r < 9 ? 1 : 2);
        segs.append(s);
        t += len;
    }
    return segs;
}

QString clockText(qint64 ms) {
    return QDateTime::fromMSecsSinceEpoch(ms).toString("yyyy-MM-dd HH:mm:ss");
}

} // namespace demo

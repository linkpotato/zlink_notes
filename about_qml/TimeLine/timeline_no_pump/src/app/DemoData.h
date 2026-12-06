#pragma once

#include <QString>
#include <QVector>

#include "timeline/TimelineTypes.h"

namespace demo {

// 造一天的假录像：录像段 + 空档交替，边界故意不整齐，方便看吸附和缩放
QVector<TimelineSegment> mockDay(qint64 dayBegin);

QString clockText(qint64 ms);   // HH:mm:ss
QString spanText(qint64 ms);    // "6.0 小时" / "35 分钟"

} // namespace demo

#pragma once

#include <QString>
#include <QVector>

#include "timeline/TimelineTypes.h"

namespace demo {

// 造一天的假录像：录像 + 空档交替，边界不整齐。
QVector<TimelineSegment> mockDay(qint64 dayBegin);

QString clockText(qint64 ms);

} // namespace demo

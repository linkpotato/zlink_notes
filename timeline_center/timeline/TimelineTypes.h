#pragma once

#include <QtGlobal>

// 录像段（回放文件区间），半开区间 [beginMs, endMs)。
// kind: 0 定时 / 1 移动侦测 / 2 告警
struct TimelineSegment {
    qint64 beginMs = 0;
    qint64 endMs = 0;
    int kind = 0;
};

#pragma once

#include <QtGlobal>

// 时间轴上的录像段（展示单位，不是存储单位）。
// - begin/end 是绝对毫秒（Unix epoch），半开区间 [beginMs, endMs)
// - 控件收到后会按 beginMs 排序，并把重叠/相接的段合并；kind 取合并后第一段的
// - 一段可以跨多个真实录像文件，UI 不关心文件边界
// - 绘制时若屏幕宽度不足 3px，会按 3px 画，避免缩到全天时看不见
// kind: 0 定时录像 / 1 移动侦测 / 2 告警
struct TimelineSegment {
    qint64 beginMs = 0;
    qint64 endMs = 0;
    int kind = 0;
};

#ifndef IDENTIFY_H
#define IDENTIFY_H

#include <stdint.h>
#include <stddef.h>
#include "track.h"

// 引用 struct sound_seg，如果你已经在其他头文件中定义，也可以 include sound_seg.h
struct sound_seg;

// 计算两个片段的相关性（点积）
int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len);

// 返回一个字符串，包含所有匹配到广告的位置区间（格式：start,end\n...）
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);

#endif // IDENTIFY_H
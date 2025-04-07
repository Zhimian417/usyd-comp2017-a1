#ifndef IDENTITY_H
#define IDENTITY_H

#include <stdint.h>
#include <stdlib.h>
#include "track.h"  // 需要 struct sound_seg 的定义

// 计算两个音频样本之间的相关性（点积）
int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len);

// 在 target 中查找与广告 ad 匹配的片段，返回一个结果字符串（例如 "0,99\n200,299"）
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);

#endif // IDENTITY_H
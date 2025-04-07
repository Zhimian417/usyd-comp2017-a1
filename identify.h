// identify.h
#ifndef IDENTIFY_H
#define IDENTIFY_H

#include <stdint.h>
#include <stddef.h>

// 提前声明结构体
struct sound_seg;

int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len);
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);

#endif
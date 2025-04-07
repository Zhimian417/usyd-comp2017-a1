#ifndef SOUND_SEG_H
#define SOUND_SEG_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// 声明结构体
struct sound_seg {
    int16_t* samples;     // 样本数组
    size_t length;        // 当前长度（有效样本数）
    size_t capacity;      // 容量（已分配的内存大小）
};

// 函数声明
struct sound_seg* tr_init(void);
bool tr_destroy(struct sound_seg* obj);
size_t tr_length(struct sound_seg* seg);
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);  // 可选也放在 identify.h

void tr_insert(struct sound_seg* src_track,
               struct sound_seg* dest_track,
               size_t destpos, size_t srcpos, size_t len);

#endif // SOUND_SEG_H
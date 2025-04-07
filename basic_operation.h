#ifndef BASIC_OPERATION_H
#define BASIC_OPERATION_H

#include <stdint.h>   // for int16_t
#include <stddef.h>   // for size_t
#include <stdbool.h>  // for bool

// 声音片段结构体
struct sound_seg {
    int16_t* samples;    // 指向声音样本的数组
    size_t length;       // 当前有效的样本数量
    size_t capacity;     // 当前已分配的空间（可以存多少样本）
};

// 获取声音片段长度
size_t tr_length(struct sound_seg* seg);

// 从声音片段中读取样本到 dest
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);

// 将 src 写入声音片段指定位置
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);

// 删除声音片段中的一段样本
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);

#endif // TRACK
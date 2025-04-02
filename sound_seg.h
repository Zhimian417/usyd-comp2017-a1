#ifndef SOUND_SEG_H
#define SOUND_SEG_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// 结构体定义：表示一个音频片段
struct sound_seg {
    int16_t* samples;    // 样本数据指针
    size_t length;       // 当前存储的样本数
    size_t capacity;     // 当前已分配的容量
};

// 初始化音轨对象，返回一个新的 sound_seg 指针
struct sound_seg* tr_init(void);

// 销毁音轨对象，释放资源
void tr_destroy(struct sound_seg* obj);

// 返回当前音轨中样本的长度
size_t tr_length(struct sound_seg* seg);

// 从 pos 开始读取 len 个样本到 dest 中
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);

// 从 src 写入 len 个样本到 track 的 pos 位置
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);

// 从 track 的 pos 开始删除 len 个样本，成功返回 true，失败返回 false
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);

// 将 src_track 的某一段插入到 dest_track 的指定位置
void tr_insert(struct sound_seg* src_track, struct sound_seg* dest_track,
               size_t destpos, size_t srcpos, size_t len);

// 用于广告识别：在 target 中识别 ad 的出现位置，返回格式化字符串（需要你 free）
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);

#endif // SOUND_SEG_H

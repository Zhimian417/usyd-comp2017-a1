#ifndef WAV_LOAD_SAVE_H
#define WAV_LOAD_SAVE_H

#include <stdint.h>
#include <stdlib.h>  // for size_t

// 从 WAV 文件 fname 中加载音频数据（跳过 44 字节 header），结果写入 dest 缓冲区
void wav_load(const char* fname, int16_t* dest);

// 将 src 缓冲区的音频数据写入为合法 WAV 文件（写入 header 和数据段）
void wav_save(const char* fname, const int16_t* src, size_t len);

#endif // WAV_LOAD_SAVE_H

#ifndef WAV_LOAD_SAVE_H
#define WAV_LOAD_SAVE_H

#include <stddef.h>
#include <stdint.h>

void wav_load(const char *fname, int16_t *dest);
void wav_save(const char *fname, const int16_t *src, size_t len);

#endif

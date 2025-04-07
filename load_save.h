#ifndef LOAD_SAVE
#define LOAD_SAVE

#include <stdint.h>
#include <stddef.h>

// Load a WAV file into buffer (skips header)
void wav_load(const char* fname, int16_t* dest);

// Save a WAV file from buffer (adds header)
void wav_save(const char* fname, int16_t* src, size_t len);

#endif
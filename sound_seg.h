#ifndef SOUND_SEG_H
#define SOUND_SEG_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

struct sound_seg {
    int16_t* samples;
    size_t length;
    size_t capacity;
};

// Basic operations
struct sound_seg* tr_init();
bool tr_destroy(struct sound_seg*);
size_t tr_length(struct sound_seg*);
void tr_read(struct sound_seg*, int16_t*, size_t, size_t);
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);
bool tr_delete_range(struct sound_seg*, size_t, size_t);
void tr_insert(struct sound_seg* src_track,
    struct sound_seg* dest_track,
    size_t destpos, size_t srcpos, size_t len);
char* tr_identify(struct sound_seg*, struct sound_seg*);

// WAV functions
void wav_load(const char* fname, int16_t* dest);
void wav_save(const char* fname, int16_t* src, size_t len);

#endif
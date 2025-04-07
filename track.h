#ifndef TRACK_H
#define TRACK_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

struct sound_seg {
    int16_t* samples;
    size_t length;
    size_t capacity;
};

// track.c
struct sound_seg* tr_init();
bool tr_destroy(struct sound_seg* obj);

// basic_operation.c
size_t tr_length(struct sound_seg* seg);
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);

// wav_load_save.c
void wav_load(const char* fname, int16_t* dest);
void wav_save(const char* fname, const int16_t* src, size_t len);

// identity.c
int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len);
char* tr_identify(struct sound_seg* target, struct sound_seg* ad);

#endif
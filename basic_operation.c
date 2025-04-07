#include "track.h"
#include <string.h>
#include <stdlib.h>

size_t tr_length(struct sound_seg* seg) {
    return seg->length;
}

void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len) {
    if (!track || !dest) return;
    memcpy(dest, track->samples + pos, len * sizeof(int16_t));
}

void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len) {
    if (!track || !src) return;
    if (pos + len > track->capacity) {
        int16_t* new_samples = realloc(track->samples, sizeof(int16_t) * (pos + len));
        if (!new_samples) return;
        track->samples = new_samples;
        track->capacity = pos + len;
    }
    if (pos + len > track->length) track->length = pos + len;
    memcpy(track->samples + pos, src, sizeof(int16_t) * len);
}

bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {
    if (!track || pos + len > track->length) return false;
    memmove(track->samples + pos, track->samples + pos + len,
            (track->length - (pos + len)) * sizeof(int16_t));
    track->length -= len;
    return true;
}
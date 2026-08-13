#ifndef SOUND_SEG_H
#define SOUND_SEG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The representation is intentionally private to sound_seg.c. */
struct sound_seg;

struct sound_seg *tr_init(void);
bool tr_destroy(struct sound_seg *track);
size_t tr_length(struct sound_seg *track);
void tr_read(struct sound_seg *track, int16_t *dest, size_t pos, size_t len);
void tr_write(struct sound_seg *track, const int16_t *src, size_t pos,
              size_t len);
bool tr_delete_range(struct sound_seg *track, size_t pos, size_t len);
void tr_insert(const struct sound_seg *src_track,
               struct sound_seg *dest_track, size_t destpos, size_t srcpos,
               size_t len);

#endif

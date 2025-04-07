#ifndef BASIC_OPERATION_H
#define BASIC_OPERATION_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "track.h"

// Destroy the sound segment and free memory
bool tr_destroy(struct sound_seg* obj);

// Return the length of the sound segment
size_t tr_length(struct sound_seg* seg);

// Read a portion of samples from the segment
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);

// Write a portion of samples into the segment
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);

// Delete a range of samples from the segment
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);

// Insert a portion of one segment into another
void tr_insert(struct sound_seg* src_track, struct sound_seg* dest_track,
               size_t destpos, size_t srcpos, size_t len);

#endif // BASIC_OPERATION_H

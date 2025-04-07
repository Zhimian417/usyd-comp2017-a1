#ifndef TRACK_H
#define TRACK_H

#include <stdint.h>  // for int16_t
#include <stddef.h>  // for size_t

// Struct definition for sound_seg
typedef struct sound_seg {
    int16_t* samples;   // Pointer to sample data
    size_t length;      // Number of samples
    size_t capacity;    // Allocated sample capacity
} sound_seg;

#endif // TRACK_H
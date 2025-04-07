#ifndef SOUND_SEG_H
#define SOUND_SEG_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

// Declare the struct
struct sound_seg {
    int16_t* samples;     
    size_t length;        
    size_t capacity;  
    
    
};

// Declare the function
struct sound_seg* tr_init(void);
bool tr_destroy(struct sound_seg* obj);
size_t tr_length(struct sound_seg* seg);
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len);
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len);
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len);

void tr_insert(struct sound_seg* src_track,
               struct sound_seg* dest_track,
               size_t destpos, size_t srcpos, size_t len);

#endif 
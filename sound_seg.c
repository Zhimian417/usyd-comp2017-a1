#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>


struct sound_seg {
    //TODO
    int16_t* samples; // To store the sample of buffer segment copied by tr_write
    size_t length; // Store how many samples has been stored by the track. Designed for tr_length
    size_t capacity; // To determine whether or not the track needs to be reallocaed when calling tr_write
};

// Load a WAV file into buffer
void wav_load(const char* filename, int16_t* dest){
    return;
}

// Create/write a WAV file from buffer
void wav_save(const char* fname, int16_t* src, size_t len){
    return;
}

// Initialize a new sound_seg object
struct sound_seg* tr_init() {
    struct sound_seg* track = calloc(1,sizeof(struct sound_seg)); // Allocatt memory for sound_seg struct and initilize all fields to 0. Return a pointer to the sound_sed struct in the heap.

    if (!track) // Avoid return a null pointer
    {
        return NULL;
    }

    return track; //Return the pointer
}

// Destroy a sound_seg object and free all allocated memory
void tr_destroy(struct sound_seg* obj) {
    
}

// Return the length of the segment
size_t tr_length(struct sound_seg* seg) {
    return (size_t)-1;
}

// Read len elements from position pos into dest
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len) {
    if (!track || !dest)
    {
        return;
    }
    memcpy(dest,track -> samples + pos,len * sizeof(int16_t));
}

// Write len elements from src into position pos
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len) {
    if (!track || !src)
    {
        return;
    }

  
    if (pos + len > track -> capacity)
    {
        int16_t* new_samples = realloc(track->samples,sizeof(int16_t) * (pos + len));
        
        if (!new_samples)
        {
            return;
        }
        track -> samples = new_samples;
        track -> capacity = pos + len;
    }

    if (pos + len > track->length)
    {
        track->length = pos + len;
    }

    memcpy(track->samples + pos, src,sizeof(int16_t) * len);
}

// Delete a range of elements from the track
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {
    return true;
}

// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad){
    return NULL;
}

// Insert a portion of src_track into dest_track at position destpos
void tr_insert(struct sound_seg* src_track,
            struct sound_seg* dest_track,
            size_t destpos, size_t srcpos, size_t len) {
    return;
}

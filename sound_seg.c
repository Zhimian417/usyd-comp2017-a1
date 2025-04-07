#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h> 
#include "wav_load_save.h"
#include "identify.h"


struct sound_seg 
{
    //TODO
    int16_t* samples; // Store the sample
    size_t length; // Indicate the how many samples in the sound_seg
    size_t capacity; // Indecate the capacity of the track, used for allocate memory
};





// Initialize a new sound_seg object
struct sound_seg* tr_init() 
{
    struct sound_seg* track = calloc(1,sizeof(struct sound_seg)); // Allocatt memory for sound_seg struct and initilize all fields to 0. Return a pointer to the sound_sed struct in the heap.

    if (!track) // Avoid calloc fail
    {
        return NULL;
    }

    return track; //Return the pointer
}

// Destroy a sound_seg object and free all allocated memory
bool tr_destroy(struct sound_seg* obj) 
{

    if (!obj) // When track is NULL, nothing to free. Return false to tell user.
    {
        return false;
    }

    free(obj -> samples); // Free the memory of the samples in the heap.

    free(obj); // Free all things associated with the track
    
    return true;
}

// Return the length of the segment
size_t tr_length(struct sound_seg* seg)
{


    return seg -> length;
}

// Read len elements from position pos into dest
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len) {

    if (!track || !dest)
    {
        return;
    }

    memcpy(dest,track -> samples + pos,len * sizeof(int16_t));
    
    return;
}

// Write len elements from src into position pos
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len) {

    if (!track || !src) // Make sure that both track and src are not NULL
    {
        return;
    }

  
    if (pos + len > track -> capacity) // If wrtten content is larger than track's capacity, increase the capacity of the track
    {
        int16_t* new_samples = realloc(track->samples,sizeof(int16_t) * (pos + len));
        
        if (!new_samples) // Deal with the situation realloc fails when there is no more capacity to allocate to track
        {
            return;
        }

        track -> samples = new_samples; 
        track -> capacity = pos + len;
    }

    if (pos + len > track->length) // Update the length of the track
    {
        track->length = pos + len;
    }

    memcpy(track->samples + pos, src,sizeof(int16_t) * len);
}

// Delete a range of elements from the track
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) 
{

    // If the track is NULL, delete operation fails.
    if (!track) 
    {
        return false;
    }

    // If the deletion range is over the length of the track, detele operation fails.
    if (pos + len > track->length)
    {
        return false;
    }

    // Copy the rest number of the samples to the part before deletion.
    memmove(track->samples + pos,track->samples + pos + len,(track->length - (pos + len)) * sizeof(int16_t));

    // improve the length of the track
    track->length = track->length - len;

    return true;
}



// Insert a portion of src_track into dest_track at position destpos
void tr_insert(struct sound_seg* src_track,
            struct sound_seg* dest_track,
            size_t destpos, size_t srcpos, size_t len) {
    return;
}
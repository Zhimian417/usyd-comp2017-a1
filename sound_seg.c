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

/*
// Load a WAV file into buffer
void wav_load(const char* fname, int16_t* dest)
{
    FILE* wav_file = fopen(fname, "rb");

    if (!wav_file) // Check that the file exists
    {
        return;
    }

    fseek(wav_file, 44, SEEK_SET); // Skip the header of the wave file

    // Read and write each sample into the dest buffer
    int16_t* ptr = dest; // Get the pointer pointing to the first sample
    while (fread(ptr, sizeof(int16_t), 1, wav_file) == 1) 
    {
        ptr = ptr + 1;
    }

    fclose(wav_file); // Close the file 
}

// Create/write a WAV file from buffer

void wav_save(const char* fname, int16_t* src, size_t len) 
{


    FILE* file = fopen(fname, "wb");

    char header[44]; // Initialise a char array to store the header
    
    memcpy(&header[0], "RIFF", 4); // ChunkID 4
    uint32_t ChunkSize = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &ChunkSize, 4); // ChunkSize 4
    memcpy(&header[8], "WAVE", 4); // Format 4
    memcpy(&header[12], "fmt ", 4); // Subchunk1ID 4

    int Subchunk1Size = 16;
    memcpy(&header[16], &Subchunk1Size, 4); // Subchunk1Size 4

    int AudioFormat = 1;
    memcpy(&header[20], &AudioFormat, 2); // Audio Format 4

    int NumChannels = 1;
    memcpy(&header[22], &NumChannels, 2); //Numchannel 2

    int SampleRate = 8000;
    memcpy(&header[24], &SampleRate, 4); // Sample Rate 4

    int BitsPerSample = 16;
    int BlockAlign = NumChannels * BitsPerSample / 8;
    int ByteRate = SampleRate * BlockAlign;
    memcpy(&header[28], &ByteRate, 4); // ByteRate 4

    memcpy(&header[32], &BlockAlign, 2);

    
    memcpy(&header[34], &BitsPerSample, 2);

    memcpy(&header[36], "data", 4);

    int Subchunk2Size = len * sizeof(int16_t);
    memcpy(&header[40], &Subchunk2Size, 4);

    // Write header and data
    fwrite(header, sizeof(char), 44, file);
    fwrite(src, sizeof(int16_t), len, file);

    fclose(file);
}

*/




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

/*

// A helper function to calculate the self-correlation and cross correlation
int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len) 
{

    int64_t sum = 0;

    for (size_t i = 0; i < len; i++) 
    {
        sum += (int64_t)ad[i] * (int64_t)piece[i];
    }

    return sum;
}

// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad){

    size_t ad_len = ad->length; // Get the length of the ad

    int64_t self_corr = correlation(ad->samples, ad->samples, ad_len); // Get the self corelation of the ad, for comparison

    size_t i = 0;
    char* result = malloc(1); // Allocate some memory for returned char array
    result[0] = '\0'; // Indicate that is is a string
    size_t result_len = 0; // Track the length of the returned string
    size_t result_cap = 1; 

    while (i <= target->length - ad_len) 
    {
        int16_t* piece = malloc(sizeof(int16_t) * ad_len); // Allocate memory for a piece of tested track
        memcpy(piece, target->samples + i, sizeof(int16_t) * ad_len);

        int64_t cross_corr = correlation(ad->samples, piece, ad_len); // Calculate the cross-corr

        free(piece); // After calculating correlation, freeing the piece of track to prevent overload

        // Check similarity
        double similarity = (double)cross_corr / self_corr;

        if (fabs(similarity) >= 0.95) // The situation where the piece is ad
        {
            char string_1[32];
            int line_len = snprintf(string_1, sizeof(string_1), "%zu,%zu\n", i, i + ad_len - 1);
            
            // Check whether or not the memory for returned string is enough
            if (result_len + line_len + 1 > result_cap) 
            {
                result = realloc(result, result_len + line_len + 1); 
                result_cap = result_len + line_len + 1;
            }

            strcpy(result + result_len, string_1); 
            result_len = result_len + line_len;

            i = i + ad_len; // Skip the ad to save time
        } 
        else 
        {
            i = i + 1;
        }
    }

    // Avoid redundant \n
    if (result_len > 0 && result[result_len - 1] == '\n') 
    {
        result[result_len - 1] = '\0';
    }

    return result;
}

*/


// Insert a portion of src_track into dest_track at position destpos
void tr_insert(struct sound_seg* src_track,
            struct sound_seg* dest_track,
            size_t destpos, size_t srcpos, size_t len) {
    return;
}
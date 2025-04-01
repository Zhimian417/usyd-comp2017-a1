#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h> 


struct sound_seg {
    //TODO
    int16_t* samples; // To store the sample of buffer segment copied by tr_write
    size_t length; // Store how many samples has been stored by the track. Designed for tr_length
    size_t capacity; // To determine whether or not the track needs to be reallocaed when calling tr_write
};

// Load a WAV file into buffer
void wav_load(const char* fname, int16_t* dest){
    FILE* file = fopen(fname, "rb");
    if (!file)
    {
        return;
    }

    fseek(file, 44, SEEK_SET); // 跳过 WAV 文件的 header

    // 每次读取一个 sample（int16_t），一直读到文件末尾
    size_t index = 0;
    while (fread(&dest[index], sizeof(int16_t), 1, file) == 1) {
        index++;
    }

    fclose(file);
}

// Create/write a WAV file from buffer
void wav_save(const char* fname, int16_t* src, size_t len){
    FILE* file = fopen(fname, "wb");

    uint8_t header[44] = {0};
    memcpy(&header[0], "RIFF", 4);
    uint32_t chunk_size = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &chunk_size, 4);
    memcpy(&header[8], "WAVE", 4);

    memcpy(&header[12], "fmt ", 4);
    uint32_t subchunk1_size = 16;
    uint16_t audio_format = 1;
    uint16_t num_channels = 1;
    uint32_t sample_rate = 8000;
    uint16_t bits_per_sample = 16;
    uint16_t block_align = num_channels * bits_per_sample / 8;
    uint32_t byte_rate = sample_rate * block_align;

    memcpy(&header[16], &subchunk1_size, 4);
    memcpy(&header[20], &audio_format, 2);
    memcpy(&header[22], &num_channels, 2);
    memcpy(&header[24], &sample_rate, 4);
    memcpy(&header[28], &byte_rate, 4);
    memcpy(&header[32], &block_align, 2);
    memcpy(&header[34], &bits_per_sample, 2);

    memcpy(&header[36], "data", 4);
    uint32_t subchunk2_size = len * sizeof(int16_t);
    memcpy(&header[40], &subchunk2_size, 4);

    fwrite(header, sizeof(uint8_t), 44, file);
    fwrite(src, sizeof(int16_t), len, file);
    fclose(file);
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
bool tr_destroy(struct sound_seg* obj) {
    if (!obj) // When track is NULL, nothing to free. Return false to tell user.
    {
        return false;
    }
    free(obj -> samples); // Free the memory of the samples in the heap.

    free(obj); // Free all things associated with the track
    
    return true;
}

// Return the length of the segment
size_t tr_length(struct sound_seg* seg) {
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
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {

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
    memmove(track->samples + pos,
            track->samples + pos + len,
            (track->length - (pos + len)) * sizeof(int16_t));

    track->length = track->length - len;

    return true;
}


int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len) {
    int64_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += (int64_t)ad[i] * (int64_t)piece[i];
    }
    return sum;
}

// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad){
    // Get the length of ad
    size_t ad_len = ad->length;

    // Get the self correlation of ad
    int64_t self_corr = correlation(ad->samples,ad->samples,ad_len);

    // Use while loop to calculate and check whether a piece of target is actually a ad
    size_t i = 0;

    char* result = malloc(1);  
    result[0] = '\0';
    size_t result_len = 0;     
    size_t result_cap = 1;
    while(i <= target->length - ad_len)
    {
        // 1. Get piece
        int16_t* piece = malloc(sizeof(int16_t) * ad_len);
        memcpy(piece, target->samples + i, sizeof(int16_t) * ad_len);

        // 2. Get cross-correlation
        int64_t cross_corr = correlation(ad->samples,piece,ad_len);

        free(piece);


        
        // 3. Check whether or not self_corr is equal to cross_corr
        double similarity = (double)cross_corr / self_corr;
        if (fabs(similarity) >= 0.95)
        {
            char string_1[32];
            //int line_len = snprintf(string_1, sizeof(string_1),"%zu,%zu\n",i,i + ad_len - 1);
            int line_len = snprintf(string_1, sizeof(string_1), "%zu,%zu", i, i + ad_len - 1);


            if(result_len + line_len + 1 > result_cap)
            {
                result = realloc(result,result_len + line_len + 1);
                result_cap = result_len + line_len + 1;
            }

            strcpy(result + result_len,string_1);
            result_len = result_len + line_len;

            if (i + ad_len <= target->length - ad_len) {
                result[result_len] = '\n';
                result_len++;
                result[result_len] = '\0';
            }

            i = i + ad_len;
        }
        else
        {
            i = i + 1;
        }
    }
    
    return result;
}

// Insert a portion of src_track into dest_track at position destpos
void tr_insert(struct sound_seg* src_track,
            struct sound_seg* dest_track,
            size_t destpos, size_t srcpos, size_t len) {
    return;
}

#include <stdint.h>  // 用于 int16_t 类型
#include <stddef.h>  // 用于 size_t 类型

struct sound_seg 
{
    //TODO
    int16_t* samples; // Store the sample
    size_t length; // Indicate the how many samples in the sound_seg
    size_t capacity; // Indecate the capacity of the track, used for allocate memory
};
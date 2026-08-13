#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "wav_load_save.h"  


void wav_load(const char* fname, int16_t* dest)
{
    FILE* wav_file = fopen(fname, "rb");

    if (!wav_file) // Check whether or not the fopen() fail
    {
        return;
    }

    fseek(wav_file, 44, SEEK_SET); // Skip the header of the file

    int16_t* ptr = dest; // Declare a pointer pointing to destination buffer

    while (fread(ptr, sizeof(int16_t), 1, wav_file) == 1) {
        ptr = ptr + 1; //load the sample one by one.
    }

    fclose(wav_file);
}

void wav_save(const char* fname, const int16_t* src, size_t len)
{
    FILE* file = fopen(fname, "wb");

    char header[44]; // Declare a char array for header of wav file

    memcpy(&header[0], "RIFF", 4);
    uint32_t ChunkSize = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &ChunkSize, 4);
    memcpy(&header[8], "WAVE", 4);
    memcpy(&header[12], "fmt ", 4);
    uint32_t Subchunk1Size = 16;
    memcpy(&header[16], &Subchunk1Size, 4);
    uint16_t AudioFormat = 1;
    memcpy(&header[20], &AudioFormat, 2);
    uint16_t NumChannels = 1;
    memcpy(&header[22], &NumChannels, 2);
    uint32_t SampleRate = 8000;
    memcpy(&header[24], &SampleRate, 4);
    uint16_t BitsPerSample = 16;
    uint16_t BlockAlign = NumChannels * BitsPerSample / 8;
    uint32_t ByteRate = SampleRate * BlockAlign;
    memcpy(&header[28], &ByteRate, 4);
    memcpy(&header[32], &BlockAlign, 2);
    memcpy(&header[34], &BitsPerSample, 2);
    memcpy(&header[36], "data", 4);
    uint32_t Subchunk2Size = (uint32_t)(len * sizeof(int16_t));
    memcpy(&header[40], &Subchunk2Size, 4);

    fwrite(header, sizeof(char), 44, file);
    fwrite(src, sizeof(int16_t), len, file);
    fclose(file);
}

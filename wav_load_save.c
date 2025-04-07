#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "wav_load_save.h"  // 记得引入声明头文件


void wav_load(const char* fname, int16_t* dest)
{
    FILE* wav_file = fopen(fname, "rb");
    if (!wav_file) return;

    fseek(wav_file, 44, SEEK_SET);
    int16_t* ptr = dest;
    while (fread(ptr, sizeof(int16_t), 1, wav_file) == 1) {
        ptr++;
    }

    fclose(wav_file);
}

void wav_save(const char* fname, int16_t* src, size_t len)
{
    FILE* file = fopen(fname, "wb");
    char header[44];

    memcpy(&header[0], "RIFF", 4);
    uint32_t ChunkSize = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &ChunkSize, 4);
    memcpy(&header[8], "WAVE", 4);
    memcpy(&header[12], "fmt ", 4);
    int Subchunk1Size = 16;
    memcpy(&header[16], &Subchunk1Size, 4);
    int AudioFormat = 1;
    memcpy(&header[20], &AudioFormat, 2);
    int NumChannels = 1;
    memcpy(&header[22], &NumChannels, 2);
    int SampleRate = 8000;
    memcpy(&header[24], &SampleRate, 4);
    int BitsPerSample = 16;
    int BlockAlign = NumChannels * BitsPerSample / 8;
    int ByteRate = SampleRate * BlockAlign;
    memcpy(&header[28], &ByteRate, 4);
    memcpy(&header[32], &BlockAlign, 2);
    memcpy(&header[34], &BitsPerSample, 2);
    memcpy(&header[36], "data", 4);
    int Subchunk2Size = len * sizeof(int16_t);
    memcpy(&header[40], &Subchunk2Size, 4);

    fwrite(header, sizeof(char), 44, file);
    fwrite(src, sizeof(int16_t), len, file);
    fclose(file);
}
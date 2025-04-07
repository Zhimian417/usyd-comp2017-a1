#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

void wav_load(const char* fname, int16_t* dest) {
    FILE* wav_file = fopen(fname, "rb");
    if (!wav_file) return;
    fseek(wav_file, 44, SEEK_SET);
    while (fread(dest, sizeof(int16_t), 1, wav_file) == 1) dest++;
    fclose(wav_file);
}

void wav_save(const char* fname, const int16_t* src, size_t len) {
    FILE* file = fopen(fname, "wb");
    char header[44];
    memcpy(&header[0], "RIFF", 4);
    uint32_t ChunkSize = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &ChunkSize, 4);
    memcpy(&header[8], "WAVE", 4);
    memcpy(&header[12], "fmt ", 4);
    int Subchunk1Size = 16, AudioFormat = 1, NumChannels = 1, SampleRate = 8000;
    int BitsPerSample = 16, BlockAlign = NumChannels * BitsPerSample / 8;
    int ByteRate = SampleRate * BlockAlign;
    memcpy(&header[16], &Subchunk1Size, 4);
    memcpy(&header[20], &AudioFormat, 2);
    memcpy(&header[22], &NumChannels, 2);
    memcpy(&header[24], &SampleRate, 4);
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
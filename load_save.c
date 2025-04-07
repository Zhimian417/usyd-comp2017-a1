#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>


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
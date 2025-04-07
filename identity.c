#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h> 
#include "basic_operation.h"
#include "sound_seg.h"       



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
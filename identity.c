#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include "track.h"

int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len) {
    int64_t sum = 0;
    for (size_t i = 0; i < len; i++)
        sum += (int64_t)ad[i] * (int64_t)piece[i];
    return sum;
}

char* tr_identify(struct sound_seg* target, struct sound_seg* ad) {
    size_t ad_len = ad->length;
    int64_t self_corr = correlation(ad->samples, ad->samples, ad_len);
    size_t i = 0, result_len = 0, result_cap = 1;
    char* result = malloc(1); result[0] = '\0';

    while (i <= target->length - ad_len) {
        int16_t* piece = malloc(sizeof(int16_t) * ad_len);
        memcpy(piece, target->samples + i, sizeof(int16_t) * ad_len);
        double similarity = (double)correlation(ad->samples, piece, ad_len) / self_corr;
        free(piece);

        if (fabs(similarity) >= 0.95) {
            char line[32];
            int line_len = snprintf(line, sizeof(line), "%zu,%zu\n", i, i + ad_len - 1);
            if (result_len + line_len + 1 > result_cap) {
                result = realloc(result, result_len + line_len + 1);
                result_cap = result_len + line_len + 1;
            }
            strcpy(result + result_len, line);
            result_len += line_len;
            i += ad_len;
        } else {
            i++;
        }
    }

    if (result_len > 0 && result[result_len - 1] == '\n')
        result[result_len - 1] = '\0';

    return result;
}
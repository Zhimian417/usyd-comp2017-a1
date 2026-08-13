#include "identify.h"
#include "sound_seg.h"

#include <stdlib.h>

int64_t correlation(const int16_t *first, const int16_t *second, size_t len)
{
    int64_t sum = 0;
    size_t i;

    for (i = 0; i < len; i++) {
        sum += (int64_t)first[i] * second[i];
    }
    return sum;
}

static char *empty_result(void)
{
    char *result = malloc(1);
    if (result != NULL) {
        result[0] = '\0';
    }
    return result;
}

static size_t append_number(char *dest, size_t value)
{
    char reversed[3 * sizeof(size_t) + 1];
    size_t digits = 0;
    size_t i;

    do {
        reversed[digits++] = (char)('0' + value % 10);
        value /= 10;
    } while (value != 0);

    for (i = 0; i < digits; i++) {
        dest[i] = reversed[digits - i - 1];
    }
    return digits;
}

char *tr_identify(const struct sound_seg *target,
                  const struct sound_seg *ad)
{
    size_t target_len = tr_length((struct sound_seg *)target);
    size_t ad_len = tr_length((struct sound_seg *)ad);
    int16_t *target_data;
    int16_t *ad_data;
    int64_t reference;
    char *result;
    size_t result_len = 0;
    size_t result_capacity = 1;
    size_t i;

    if (ad_len == 0 || ad_len > target_len) {
        return empty_result();
    }

    target_data = malloc(target_len * sizeof(*target_data));
    ad_data = malloc(ad_len * sizeof(*ad_data));
    result = empty_result();
    if (target_data == NULL || ad_data == NULL || result == NULL) {
        free(target_data);
        free(ad_data);
        free(result);
        return NULL;
    }

    tr_read((struct sound_seg *)target, target_data, 0, target_len);
    tr_read((struct sound_seg *)ad, ad_data, 0, ad_len);
    reference = correlation(ad_data, ad_data, ad_len);
    if (reference <= 0) {
        free(target_data);
        free(ad_data);
        return result;
    }

    i = 0;
    while (i + ad_len <= target_len) {
        int64_t score = correlation(ad_data, target_data + i, ad_len);

        /* score/reference >= 0.95, expressed without floating point. */
        if ((long double)score * 100.0L >=
            (long double)reference * 95.0L) {
            char line[6 * sizeof(size_t) + 3];
            size_t written = append_number(line, i);
            size_t separator = result_len == 0 ? 0 : 1;
            size_t needed;

            line[written++] = ',';
            written += append_number(line + written, i + ad_len - 1);
            needed = result_len + separator + written + 1;

            if (needed > result_capacity) {
                char *grown = realloc(result, needed);
                if (grown == NULL) {
                    free(result);
                    free(target_data);
                    free(ad_data);
                    return NULL;
                }
                result = grown;
                result_capacity = needed;
            }
            if (separator != 0) {
                result[result_len++] = '\n';
            }
            for (size_t j = 0; j < written; j++) {
                result[result_len++] = line[j];
            }
            result[result_len] = '\0';
            i += ad_len;
        } else {
            i++;
        }
    }

    free(target_data);
    free(ad_data);
    return result;
}

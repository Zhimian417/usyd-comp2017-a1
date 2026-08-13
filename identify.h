#ifndef IDENTIFY_H
#define IDENTIFY_H

#include <stdint.h>
#include <stddef.h>

struct sound_seg;

int64_t correlation(const int16_t *first, const int16_t *second, size_t len);
char *tr_identify(const struct sound_seg *target,
                  const struct sound_seg *ad);

#endif

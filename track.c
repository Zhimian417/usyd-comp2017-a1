#include "track.h"
#include <stdlib.h>

struct sound_seg* tr_init() {
    struct sound_seg* track = calloc(1, sizeof(struct sound_seg));
    return track;
}

bool tr_destroy(struct sound_seg* obj) {
    if (!obj) return false;
    free(obj->samples);
    free(obj);
    return true;
}
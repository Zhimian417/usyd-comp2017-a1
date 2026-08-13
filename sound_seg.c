#include "sound_seg.h"

#include <stdlib.h>

/*
 * A sample_value is the shared backing store for one sample.  Several nodes,
 * possibly in different tracks, may point at the same value.
 */
struct sample_value {
    int16_t value;
    size_t references;
};

/*
 * Nodes describe occurrences of samples in tracks.  Keeping nodes stable in
 * memory also lets us represent the direct parent-child relationship created
 * by tr_insert.
 */
struct sample_node {
    struct sample_value *sample;
    struct sample_node *previous;
    struct sample_node *next;

    struct sample_node *parent;
    struct sample_node *first_child;
    struct sample_node *previous_sibling;
    struct sample_node *next_sibling;
};

struct sound_seg {
    struct sample_node *head;
    struct sample_node *tail;
    size_t length;
};

static struct sample_node *node_at(const struct sound_seg *track, size_t pos)
{
    struct sample_node *node;
    size_t i;

    if (pos < track->length / 2) {
        node = track->head;
        for (i = 0; i < pos; i++) {
            node = node->next;
        }
    } else {
        node = track->tail;
        for (i = track->length; i > pos + 1; i--) {
            node = node->previous;
        }
    }
    return node;
}

static struct sample_value *sample_create(int16_t value)
{
    struct sample_value *sample = malloc(sizeof(*sample));
    if (sample != NULL) {
        sample->value = value;
        sample->references = 1;
    }
    return sample;
}

static struct sample_node *node_create(struct sample_value *sample)
{
    struct sample_node *node = calloc(1, sizeof(*node));
    if (node != NULL) {
        node->sample = sample;
    }
    return node;
}

static void detach_from_parent(struct sample_node *node)
{
    if (node->parent == NULL) {
        return;
    }

    if (node->previous_sibling != NULL) {
        node->previous_sibling->next_sibling = node->next_sibling;
    } else {
        node->parent->first_child = node->next_sibling;
    }
    if (node->next_sibling != NULL) {
        node->next_sibling->previous_sibling = node->previous_sibling;
    }

    node->parent = NULL;
    node->previous_sibling = NULL;
    node->next_sibling = NULL;
}

static void attach_to_parent(struct sample_node *child,
                             struct sample_node *parent)
{
    child->parent = parent;
    child->next_sibling = parent->first_child;
    if (parent->first_child != NULL) {
        parent->first_child->previous_sibling = child;
    }
    parent->first_child = child;
}

static void release_node(struct sample_node *node)
{
    struct sample_node *child = node->first_child;

    detach_from_parent(node);
    while (child != NULL) {
        struct sample_node *next = child->next_sibling;
        child->parent = NULL;
        child->previous_sibling = NULL;
        child->next_sibling = NULL;
        child = next;
    }

    node->sample->references--;
    if (node->sample->references == 0) {
        free(node->sample);
    }
    free(node);
}

static void insert_before(struct sound_seg *track, struct sample_node *before,
                          struct sample_node *node)
{
    if (before == NULL) {
        node->previous = track->tail;
        if (track->tail != NULL) {
            track->tail->next = node;
        } else {
            track->head = node;
        }
        track->tail = node;
    } else {
        node->previous = before->previous;
        node->next = before;
        if (before->previous != NULL) {
            before->previous->next = node;
        } else {
            track->head = node;
        }
        before->previous = node;
    }
    track->length++;
}

struct sound_seg *tr_init(void)
{
    return calloc(1, sizeof(struct sound_seg));
}

bool tr_destroy(struct sound_seg *track)
{
    struct sample_node *node;

    if (track == NULL) {
        return false;
    }

    node = track->head;
    while (node != NULL) {
        struct sample_node *next = node->next;
        release_node(node);
        node = next;
    }
    free(track);
    return true;
}

size_t tr_length(struct sound_seg *track)
{
    return track->length;
}

void tr_read(struct sound_seg *track, int16_t *dest, size_t pos, size_t len)
{
    struct sample_node *node;
    size_t i;

    if (len == 0) {
        return;
    }
    node = node_at(track, pos);
    for (i = 0; i < len; i++) {
        dest[i] = node->sample->value;
        node = node->next;
    }
}

void tr_write(struct sound_seg *track, const int16_t *src, size_t pos,
              size_t len)
{
    struct sample_node *node = pos < track->length ? node_at(track, pos) : NULL;
    size_t i;

    for (i = 0; i < len; i++) {
        if (node != NULL) {
            node->sample->value = src[i];
            node = node->next;
        } else {
            struct sample_value *sample = sample_create(src[i]);
            struct sample_node *new_node;

            if (sample == NULL) {
                return;
            }
            new_node = node_create(sample);
            if (new_node == NULL) {
                free(sample);
                return;
            }
            insert_before(track, NULL, new_node);
        }
    }
}

bool tr_delete_range(struct sound_seg *track, size_t pos, size_t len)
{
    struct sample_node *node;
    struct sample_node *check;
    size_t i;

    if (len == 0) {
        return true;
    }
    node = node_at(track, pos);
    check = node;
    for (i = 0; i < len; i++) {
        if (check->first_child != NULL) {
            return false;
        }
        check = check->next;
    }

    for (i = 0; i < len; i++) {
        struct sample_node *next = node->next;

        if (node->previous != NULL) {
            node->previous->next = node->next;
        } else {
            track->head = node->next;
        }
        if (node->next != NULL) {
            node->next->previous = node->previous;
        } else {
            track->tail = node->previous;
        }
        release_node(node);
        track->length--;
        node = next;
    }
    return true;
}

void tr_insert(const struct sound_seg *src_track,
               struct sound_seg *dest_track, size_t destpos, size_t srcpos,
               size_t len)
{
    struct sample_node **sources;
    struct sample_node *source;
    struct sample_node *before;
    size_t i;

    if (len == 0) {
        return;
    }

    /* Save source node addresses first so self-insertion is well-defined. */
    sources = malloc(len * sizeof(*sources));
    if (sources == NULL) {
        return;
    }
    source = node_at(src_track, srcpos);
    for (i = 0; i < len; i++) {
        sources[i] = source;
        source = source->next;
    }

    before = destpos < dest_track->length ? node_at(dest_track, destpos) : NULL;
    for (i = 0; i < len; i++) {
        struct sample_node *child = node_create(sources[i]->sample);
        if (child == NULL) {
            break;
        }
        sources[i]->sample->references++;
        attach_to_parent(child, sources[i]);
        insert_before(dest_track, before, child);
    }
    free(sources);
}

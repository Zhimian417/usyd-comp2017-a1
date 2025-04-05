#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

struct node {
    int16_t* samples;
    size_t start;
    size_t length;
    struct sound_seg* parent_track;
    struct node* parent_node;
    int child_count;
    struct node* next;
    struct node* prev;
};

struct sound_seg {
    struct node* head;
    struct node* tail;
    size_t length;
};

struct sound_seg* tr_init() {
    struct sound_seg* track = calloc(1, sizeof(struct sound_seg));
    return track;
}

bool tr_destroy(struct sound_seg* obj) {
    if (!obj) return false;
    struct node* current = obj->head;
    while (current) {
        struct node* next = current->next;
        if (!current->parent_node && current->child_count == 0) {
            free(current->samples);
        }
        free(current);
        current = next;
    }
    free(obj);
    return true;
}

size_t tr_length(const struct sound_seg* track) {
    size_t total = 0;
    struct node* current = track->head;
    while (current) {
        total += current->length;
        current = current->next;
    }
    return total;
}

void tr_write(struct sound_seg* track, int16_t buf[], size_t pos, size_t len) {
    if (!track || len == 0) return;
    size_t skipped = 0;
    struct node* current = track->head;
    while (current && skipped + current->length <= pos) {
        skipped += current->length;
        current = current->next;
    }
    size_t offset = pos - skipped;
    size_t written = 0;
    while (current && written < len) {
        size_t space = current->length - offset;
        size_t to_write = (len - written < space) ? (len - written) : space;
        memcpy(current->samples + current->start + offset, buf + written, to_write * sizeof(int16_t));
        written += to_write;
        current = current->next;
        offset = 0;
    }
    if (written < len) {
        struct node* tail = track->tail;
        struct node* newnode = malloc(sizeof(struct node));
        newnode->length = len - written;
        newnode->samples = malloc(sizeof(int16_t) * newnode->length);
        memcpy(newnode->samples, buf + written, sizeof(int16_t) * newnode->length);
        newnode->start = 0;
        newnode->parent_node = NULL;
        newnode->child_count = 0;
        newnode->parent_track = track;
        newnode->next = NULL;
        if (tail) {
            tail->next = newnode;
            newnode->prev = tail;
            track->tail = newnode;
        } else {
            track->head = newnode;
            track->tail = newnode;
            newnode->prev = NULL;
        }
    }
    size_t new_length = pos + len;
    if (new_length > track->length) track->length = new_length;
}

bool tr_delete_range(struct sound_seg *track, size_t start_pos, size_t length) {
    if (!track || length == 0 || start_pos + length > tr_length(track)) return false;
    struct node *current = track->head;
    struct node *prev = NULL;
    size_t skipped = 0;
    while (current && skipped < start_pos + length) {
        size_t seg_start = skipped;
        size_t seg_end = skipped + current->length;
        struct node *next = current->next;
        if (seg_end <= start_pos || seg_start >= start_pos + length) {
            prev = current;
        } else {
            size_t del_from = (start_pos > seg_start) ? start_pos - seg_start : 0;
            size_t del_to = (seg_end > start_pos + length) ? start_pos + length - seg_start : current->length;
            if (del_from == 0 && del_to == current->length) {
                if (!prev) track->head = next;
                else prev->next = next;
                if (track->tail == current) track->tail = prev;
                if (!current->parent_node && current->child_count == 0) free(current->samples);
                free(current);
            } else {
                size_t new_len = current->length - (del_to - del_from);
                int16_t *new_samples = malloc(sizeof(int16_t) * new_len);
                memcpy(new_samples, current->samples, del_from * sizeof(int16_t));
                memcpy(new_samples + del_from, current->samples + del_to, (current->length - del_to) * sizeof(int16_t));
                if (!current->parent_node && current->child_count == 0) free(current->samples);
                current->samples = new_samples;
                current->length = new_len;
                prev = current;
            }
        }
        skipped += current ? current->length : 0;
        current = next;
    }
    track->length = tr_length(track);
    return true;
}

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

// Node structure representing a segment of a track
struct node {
    int16_t *samples;           // Pointer to the sample data (may be shared with parent)
    size_t start;               // Offset into samples where this segment's data begins
    size_t length;             // Number of samples in this segment
    struct node *parent_node;   // Pointer to parent segment (NULL if this segment owns its memory)
    int child_count;           // Number of child segments referencing this segment
    struct node *next;         // Next segment in track
    struct node *prev;         // Previous segment in track
};

// Track structure (opaque to users of the API)
struct sound_seg {
    struct node *head;
    struct node *tail;
    size_t length;             // total number of samples in the track
};

// Initialize a new empty track
struct sound_seg* tr_init() {
    struct sound_seg *track = calloc(1, sizeof(struct sound_seg));
    if (!track) return NULL;
    return track;
}

// Destroy a track and free all associated resources
bool tr_destroy(struct sound_seg* track) {
    if (!track) return false;
    struct node *cur = track->head;
    while (cur) {
        struct node *next = cur->next;
        // If this node owns its memory (no parent) and has no children, free its data
        if (cur->parent_node == NULL && cur->child_count == 0) {
            free(cur->samples);
        }
        // If this node has a parent, decrement the parent's child count (we are removing this child)
        if (cur->parent_node != NULL) {
            cur->parent_node->child_count--;
        }
        free(cur);
        cur = next;
    }
    free(track);
    return true;
}

// Get the number of samples in the track
size_t tr_length(const struct sound_seg* track) {
    if (!track) return 0;
    return track->length;
}

// Read len samples from track starting at position pos into dest buffer
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len) {
    if (!track || !dest || len == 0) return;
    if (pos >= track->length) {
        // If starting position is beyond end of track, output silence (0s)
        memset(dest, 0, len * sizeof(int16_t));
        return;
    }
    if (pos + len > track->length) {
        // Adjust len to not read beyond track end
        len = track->length - pos;
    }
    size_t copied = 0;
    size_t track_idx = 0;
    struct node *cur = track->head;
    // Find the segment containing position pos
    while (cur && track_idx + cur->length <= pos) {
        track_idx += cur->length;
        cur = cur->next;
    }
    // Now cur is the segment where pos falls (or the first after pos)
    while (cur && copied < len) {
        size_t seg_start_idx = track_idx;
        size_t seg_end_idx = track_idx + cur->length;
        if (seg_end_idx <= pos) {
            // This segment is entirely before the read range
        } else if (seg_start_idx <= pos && pos < seg_end_idx) {
            // The read starts inside this segment
            size_t offset = pos - seg_start_idx;
            size_t to_copy = cur->length - offset;
            if (to_copy > len - copied) {
                to_copy = len - copied;
            }
            memcpy(dest + copied, cur->samples + cur->start + offset, to_copy * sizeof(int16_t));
            copied += to_copy;
            pos += to_copy;
        } else {
            // We have passed the starting point, copy from beginning of this segment
            size_t to_copy = cur->length;
            if (to_copy > len - copied) {
                to_copy = len - copied;
            }
            memcpy(dest + copied, cur->samples + cur->start, to_copy * sizeof(int16_t));
            copied += to_copy;
            pos += to_copy;
        }
        track_idx += cur->length;
        cur = cur->next;
    }
    // If there is any remainder (in case pos+len was beyond original track length), fill with 0
    while (copied < len) {
        dest[copied++] = 0;
    }
}

// Write len samples from src buffer into track starting at position pos
// Overwrites existing samples in the range, and extends track length if needed.
void tr_write(struct sound_seg* track, const int16_t* src, size_t pos, size_t len) {
    if (!track || !src || len == 0) return;
    // If writing beyond current end, extend track with silence up to pos
    if (pos > track->length) {
        size_t gap_len = pos - track->length;
        struct node *gap = malloc(sizeof(struct node));
        if (!gap) return;
        gap->samples = calloc(gap_len, sizeof(int16_t));  // allocate and zero out
        if (!gap->samples) { free(gap); return; }
        gap->start = 0;
        gap->length = gap_len;
        gap->parent_node = NULL;
        gap->child_count = 0;
        gap->prev = track->tail;
        gap->next = NULL;
        if (track->tail) {
            track->tail->next = gap;
        } else {
            track->head = gap;
        }
        track->tail = gap;
        track->length += gap_len;
    }
    // Clamp pos to track->length (pos could be extended by the above)
    if (pos > track->length) pos = track->length;
    size_t track_idx = 0;
    struct node *cur = track->head;
    // Find the segment containing pos (or first after pos)
    while (cur && track_idx + cur->length <= pos) {
        track_idx += cur->length;
        cur = cur->next;
    }
    size_t written = 0;
    // Write into existing segments as far as possible
    if (cur && track_idx < pos) {
        // pos falls in the middle of this segment
        size_t offset_in_seg = pos - track_idx;
        while (cur && written < len) {
            size_t space = cur->length - offset_in_seg;
            size_t to_write = (len - written < space) ? (len - written) : space;
            memcpy(cur->samples + cur->start + offset_in_seg, src + written, to_write * sizeof(int16_t));
            written += to_write;
            pos += to_write;
            // Move to next segment
            offset_in_seg = 0;
            track_idx += cur->length;
            cur = cur->next;
        }
    }
    // If more data remains to write (i.e., beyond current track length), append new segment(s)
    if (written < len) {
        size_t remaining = len - written;
        struct node *newnode = malloc(sizeof(struct node));
        if (!newnode) return;
        newnode->samples = malloc(remaining * sizeof(int16_t));
        if (!newnode->samples) { free(newnode); return; }
        memcpy(newnode->samples, src + written, remaining * sizeof(int16_t));
        newnode->start = 0;
        newnode->length = remaining;
        newnode->parent_node = NULL;
        newnode->child_count = 0;
        newnode->prev = track->tail;
        newnode->next = NULL;
        if (track->tail) {
            track->tail->next = newnode;
        } else {
            track->head = newnode;
        }
        track->tail = newnode;
        track->length += remaining;
        written += remaining;
    }
    // Update track length if write extended beyond original length
    if (pos + len > track->length) {
        track->length = pos + len;
    }
}

// Delete len samples from track starting at position pos
// Returns true on success, false if deletion failed (e.g., trying to delete a shared segment)
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {
    if (!track || len == 0) return false;
    if (pos >= track->length) {
        // Nothing to delete if start is beyond track end
        return true;
    }
    if (pos + len > track->length) {
        // Adjust len to delete up to end of track
        len = track->length - pos;
    }
    // Check if any segment in the delete range has children (shared data)
    struct node *cur = track->head;
    size_t index = 0;
    while (cur && index < pos + len) {
        size_t seg_start = index;
        size_t seg_end = index + cur->length;
        if (seg_end <= pos || seg_start >= pos + len) {
            // segment is completely outside deletion range
            index += cur->length;
            cur = cur->next;
            continue;
        }
        if (cur->child_count > 0) {
            // Cannot delete because this segment has children referencing it
            return false;
        }
        index += cur->length;
        cur = cur->next;
    }
    // Perform the deletion
    cur = track->head;
    index = 0;
    bool deleted_any = false;
    while (cur && index < pos + len) {
        struct node *next = cur->next;
        size_t seg_start = index;
        size_t seg_end = index + cur->length;
        if (seg_end <= pos || seg_start >= pos + len) {
            // segment is completely before or after the deletion range
            index += cur->length;
            cur = next;
            continue;
        }
        // Determine the portion of this segment to delete
        size_t del_from = (pos > seg_start) ? (pos - seg_start) : 0;
        size_t del_to = (seg_end > pos + len) ? (pos + len - seg_start) : cur->length;
        if (del_from == 0 && del_to == cur->length) {
            // Delete the entire segment
            if (cur->prev) cur->prev->next = cur->next;
            else track->head = cur->next;
            if (cur->next) cur->next->prev = cur->prev;
            else track->tail = cur->prev;
            track->length -= cur->length;
            // If segment was a child referencing parent, update parent child count
            if (cur->parent_node) {
                cur->parent_node->child_count--;
            }
            // Free memory if owned and not shared
            if (cur->parent_node == NULL && cur->child_count == 0) {
                free(cur->samples);
            }
            free(cur);
            deleted_any = true;
        } else {
            // Partial deletion within this segment
            size_t remove_count = del_to - del_from;
            size_t new_len = cur->length - remove_count;
            int16_t *new_data = malloc(new_len * sizeof(int16_t));
            if (!new_data) return false;
            // Copy data before the deleted portion
            if (del_from > 0) {
                memcpy(new_data, cur->samples + cur->start, del_from * sizeof(int16_t));
            }
            // Copy data after the deleted portion
            if (del_to < cur->length) {
                memcpy(new_data + del_from,
                       cur->samples + cur->start + del_to,
                       (cur->length - del_to) * sizeof(int16_t));
            }
            // If segment was referencing a parent, detach from parent
            if (cur->parent_node) {
                cur->parent_node->child_count--;
            }
            // Free old memory if it was owned and not shared
            if (cur->parent_node == NULL && cur->child_count == 0) {
                free(cur->samples);
            }
            // Update segment to use the new data
            cur->samples = new_data;
            cur->start = 0;
            cur->parent_node = NULL;  // now this segment owns its data
            cur->length = new_len;
            track->length -= remove_count;
            deleted_any = true;
        }
        index = seg_end;
        cur = next;
    }
    return deleted_any;
}

// Identify occurrences of ad track within target track using cross-correlation
// Returns a dynamically allocated string of index pairs or an empty string if none.
char* tr_identify(const struct sound_seg* target, const struct sound_seg* ad) {
    // Prepare an empty string for default return
    char *result_str = malloc(1);
    if (!result_str) return NULL;
    result_str[0] = '\0';
    if (!target || !ad) {
        return result_str;
    }
    size_t target_len = target->length;
    size_t ad_len = ad->length;
    if (ad_len == 0 || target_len < ad_len) {
        // No possible occurrences
        return result_str;
    }
    // Read entire target and ad into buffers for correlation
    int16_t *target_buf = malloc(target_len * sizeof(int16_t));
    int16_t *ad_buf = malloc(ad_len * sizeof(int16_t));
    if (!target_buf || !ad_buf) {
        free(target_buf);
        free(ad_buf);
        return result_str;
    }
    tr_read((struct sound_seg*)target, target_buf, 0, target_len);
    tr_read((struct sound_seg*)ad, ad_buf, 0, ad_len);
    // Compute autocorrelation of ad (reference correlation at zero lag)
    long long ref_corr = 0;
    for (size_t i = 0; i < ad_len; ++i) {
        long long sample = ad_buf[i];
        ref_corr += sample * sample;
    }
    double threshold = 0.95 * ref_corr;
    // Prepare output string buffer
    size_t capacity = 128;
    result_str = realloc(result_str, capacity);
    if (!result_str) {
        free(target_buf);
        free(ad_buf);
        return NULL;
    }
    result_str[0] = '\0';
    size_t res_len = 0;
    // Slide over target buffer and compute cross-correlation with ad
    for (size_t i = 0; i + ad_len <= target_len; ++i) {
        long long cross_corr = 0;
        for (size_t j = 0; j < ad_len; ++j) {
            cross_corr += (long long)target_buf[i + j] * ad_buf[j];
        }
        if (cross_corr >= threshold) {
            // Found an occurrence at i (from i to i+ad_len-1)
            char index_pair[64];
            snprintf(index_pair, sizeof(index_pair), "%zu,%zu", i, i + ad_len - 1);
            size_t pair_len = strlen(index_pair);
            // Ensure result_str has enough space for this pair and possibly newline
            size_t needed = pair_len + (res_len > 0 ? 1 : 0) + 1;
            if (res_len + needed > capacity) {
                while (res_len + needed > capacity) {
                    capacity *= 2;
                }
                char *new_buf = realloc(result_str, capacity);
                if (!new_buf) {
                    free(result_str);
                    free(target_buf);
                    free(ad_buf);
                    return NULL;
                }
                result_str = new_buf;
            }
            if (res_len > 0) {
                result_str[res_len++] = '\n';
            }
            memcpy(result_str + res_len, index_pair, pair_len);
            res_len += pair_len;
            result_str[res_len] = '\0';
            // Skip ahead by the length of ad to avoid overlapping matches
            i += ad_len - 1;
        }
    }
    // If no matches found, return empty string (result_str is already empty)
    free(target_buf);
    free(ad_buf);
    return result_str;
}

// Insert len samples from src_track (starting at srcpos) into dest_track at position destpos
void tr_insert(const struct sound_seg* src_track, struct sound_seg* dest_track,
               size_t destpos, size_t srcpos, size_t len) {
    if (!src_track || !dest_track || len == 0) return;
    if (srcpos + len > src_track->length) {
        // Source range is out of bounds
        return;
    }
    // Build a linked list of new segments referencing the source portion
    struct node *insert_head = NULL;
    struct node *insert_tail = NULL;
    struct node *src_node = src_track->head;
    size_t src_index = 0;
    size_t gathered = 0;
    while (src_node && gathered < len) {
        size_t seg_start = src_index;
        size_t seg_end = src_index + src_node->length;
        if (seg_end <= srcpos || seg_start >= srcpos + len) {
            // segment outside of desired range
        } else {
            // Portion of this segment is within [srcpos, srcpos+len)
            size_t start_in_seg = (srcpos > seg_start) ? (srcpos - seg_start) : 0;
            size_t end_in_seg = (seg_end < srcpos + len) ? src_node->length : (srcpos + len - seg_start);
            size_t part_len = end_in_seg - start_in_seg;
            struct node *child = malloc(sizeof(struct node));
            if (!child) {
                // Cleanup already created nodes on failure
                struct node *tmp = insert_head;
                while (tmp) {
                    struct node *to_free = tmp;
                    tmp = tmp->next;
                    if (to_free->parent_node) {
                        to_free->parent_node->child_count--;
                    }
                    free(to_free);
                }
                return;
            }
            child->samples = src_node->samples;
            child->start = src_node->start + start_in_seg;
            child->length = part_len;
            child->parent_node = (struct node*)src_node;
            child->child_count = 0;
            child->next = NULL;
            child->prev = NULL;
            // Increment parent node's child count since we're referencing its data
            ((struct node*)src_node)->child_count++;
            // Append the new child segment to our insert list
            if (!insert_head) {
                insert_head = child;
                insert_tail = child;
            } else {
                insert_tail->next = child;
                child->prev = insert_tail;
                insert_tail = child;
            }
            gathered += part_len;
        }
        src_index += src_node->length;
        src_node = src_node->next;
    }
    if (!insert_head) {
        return;  // nothing to insert
    }
    // Clamp destpos to dest_track length
    if (destpos > dest_track->length) destpos = dest_track->length;
    // Find insertion point in dest_track
    struct node *dest_node = dest_track->head;
    size_t dest_index = 0;
    while (dest_node && dest_index + dest_node->length < destpos) {
        dest_index += dest_node->length;
        dest_node = dest_node->next;
    }
    if (dest_node && dest_index < destpos) {
        // Insertion in the middle of dest_node
        size_t offset = destpos - dest_index;
        // Split dest_node into two parts: left (before insertion) and right (after insertion)
        struct node *left = malloc(sizeof(struct node));
        struct node *right = malloc(sizeof(struct node));
        if (!left || !right) {
            free(left);
            free(right);
            // Roll back created insert list
            struct node *tmp = insert_head;
            while (tmp) {
                struct node *to_free = tmp;
                tmp = tmp->next;
                if (to_free->parent_node) {
                    to_free->parent_node->child_count--;
                }
                free(to_free);
            }
            return;
        }
        // Allocate and copy left part
        left->length = offset;
        left->samples = malloc(offset * sizeof(int16_t));
        if (!left->samples) {
            free(left); free(right);
            struct node *tmp = insert_head;
            while (tmp) {
                struct node *to_free = tmp;
                tmp = tmp->next;
                if (to_free->parent_node) {
                    to_free->parent_node->child_count--;
                }
                free(to_free);
            }
            return;
        }
        memcpy(left->samples, dest_node->samples + dest_node->start, offset * sizeof(int16_t));
        left->start = 0;
        left->parent_node = NULL;
        left->child_count = 0;
        // Allocate and copy right part
        right->length = dest_node->length - offset;
        right->samples = malloc(right->length * sizeof(int16_t));
        if (!right->samples) {
            free(left->samples); free(left);
            free(right);
            struct node *tmp = insert_head;
            while (tmp) {
                struct node *to_free = tmp;
                tmp = tmp->next;
                if (to_free->parent_node) {
                    to_free->parent_node->child_count--;
                }
                free(to_free);
            }
            return;
        }
        memcpy(right->samples, dest_node->samples + dest_node->start + offset, right->length * sizeof(int16_t));
        right->start = 0;
        right->parent_node = NULL;
        right->child_count = 0;
        // Link the new left, insert list, and right segments in place of dest_node
        left->prev = dest_node->prev;
        left->next = insert_head;
        insert_head->prev = left;
        insert_tail->next = right;
        right->prev = insert_tail;
        right->next = dest_node->next;
        if (right->next) right->next->prev = right;
        if (left->prev) {
            left->prev->next = left;
        } else {
            dest_track->head = left;
        }
        if (right->next == NULL) {
            dest_track->tail = right;
        }
        // Update parent/child relationships for removed dest_node
        if (dest_node->parent_node) {
            dest_node->parent_node->child_count--;
        }
        // If dest_node had children referencing it, they still point to dest_node->samples.
        // We leave dest_node->samples allocated (skipped freeing below) so they remain valid,
        // but dest_node is being removed, so their parent_node pointer becomes dangling (unresolved without tr_resolve).
        // This scenario is not allowed by spec restrictions (and would be handled by tr_resolve if needed).
        if (dest_node->parent_node == NULL && dest_node->child_count == 0) {
            free(dest_node->samples);
        }
        free(dest_node);
    } else {
        // Insertion at a segment boundary or at the very end of the track
        struct node *prev_node = dest_node ? dest_node->prev : dest_track->tail;
        if (prev_node) {
            prev_node->next = insert_head;
        } else {
            // inserting at the beginning
            dest_track->head = insert_head;
        }
        insert_head->prev = prev_node;
        if (dest_node) {
            dest_node->prev = insert_tail;
        } else {
            // inserting at end
            dest_track->tail = insert_tail;
        }
        insert_tail->next = dest_node;
    }
    // Update track length to include inserted samples
    dest_track->length += len;
}

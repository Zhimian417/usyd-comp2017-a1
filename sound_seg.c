#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <math.h> 



// We must create a data structure called node. It is a segment of track for implementing tr_insert()
struct node {
    int16_t* samples; // A piece of sample stored in the heap, with allocated memory
    size_t start; // The start index of the segment in parent segment
    size_t length; // The length of the segment

    struct sound_seg* parent_track; // Point to the parent track, which makes us maintain parent-child relationship.
    struct node* parent_node; // Change simoutaneously when calling tr_write()
    int child_count; // Record how many child are referencing the piece of segment

    struct node* next; // Point to the last segment in a track
    struct node* prev; // Point to the next segment in a track

};

// It is essentially a double linked list to link node together
struct sound_seg 
{
    struct node* head; // Point to the first node of the track
    struct node* tail; // Point to the last node of the track

    size_t length; // Record the length of the track, for tr_length()
};

struct sound_seg* tr_init()
{
    struct sound_seg* track = calloc(1,sizeof(struct sound_seg));

    if(!track)
    {
        return NULL;
    }

    track -> head = NULL;
    track -> tail = NULL;
    track -> length = 0;

    return track;
}

bool tr_destroy(struct sound_seg* obj) {
    if (!obj) return false;

    struct node* current = obj->head;
    while (current) {
        struct node* next = current->next;

        if (current->parent_node == NULL && current->child_count == 0) {
            free(current->samples);
        }

        free(current);
        current = next;
    }

    free(obj);
    return true;
}

size_t tr_length(const struct sound_seg* track)
{
    if(!track)
    {
        return 0;
    }

    size_t total = 0;
    struct node* current = track->head;
    while(current)
    {
        total = total + current->length;
        current = current->next;
    }

    return total;

}

void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len)
{
    if (!track || !dest)
    {
        return;
    }

    size_t copied = 0;
    size_t skipped = 0;
    struct node* current = track -> head;

    while (current && copied < len)
    {
        if(skipped + current -> length <= pos)
        {
            //这一段还没有到pos，继续跳过
            skipped = skipped + current -> length;
            current = current -> next;
            continue;
        }
        

        //到达目的段
        size_t local_pos;
        if (pos > skipped) {
            // 当前目标位置还没到达，说明我们要从当前段的中间读
            local_pos = pos - skipped;
        } else {
            // 已经跳到了目标位置或之后，从当前段的开头开始读
            local_pos = 0;
        }

        // 当前段中，从 local_pos 到末尾还剩多少个样本可以读？
        size_t samples_remaining_in_segment = current->length - local_pos;

        // 我们还需要读多少个样本？
        size_t samples_needed = len - copied;

        // 实际这次最多能读多少？取两者中较小值
        size_t to_copy;
        if (samples_needed < samples_remaining_in_segment) {
            to_copy = samples_needed;
        } else {
            to_copy = samples_remaining_in_segment;
        }

        memcpy(dest + copied,
            current->samples + current->start + local_pos,
            sizeof(int16_t) * to_copy);

        copied += to_copy;
        skipped += current->length;
        current = current->next;
    }
}

void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len) {
    if (!track || !src || len == 0) return;

    size_t original_len = tr_length(track);
    if (pos > original_len) return;

    size_t skipped = 0;
    struct node* current = track->head;

    struct node* insert_after = NULL;
    struct node* insert_before = NULL;

    while (current) {
        struct node* next = current->next;
        struct node* prev = current->prev;

        size_t seg_start = skipped;
        size_t seg_end = skipped + current->length;
        size_t write_start = pos;
        size_t write_end = pos + len;

        if (seg_end <= write_start || seg_start >= write_end) {
            skipped += current->length;
            current = next;
            continue;
        }

        // 有重叠，处理前段保留
        if (write_start > seg_start) {
            size_t front_len = write_start - seg_start;

            struct node* front = malloc(sizeof(struct node));
            front->samples = malloc(sizeof(int16_t) * front_len);
            memcpy(front->samples, current->samples + current->start, sizeof(int16_t) * front_len);

            front->start = 0;
            front->length = front_len;
            front->parent_node = NULL;
            front->child_count = 0;
            front->parent_track = track;
            front->prev = prev;
            front->next = NULL;

            if (prev) prev->next = front;
            else track->head = front;

            insert_after = front;
            prev = front;
        }

        // 处理后段保留
        if (write_end < seg_end) {
            size_t tail_len = seg_end - write_end;

            struct node* tail = malloc(sizeof(struct node));
            tail->samples = malloc(sizeof(int16_t) * tail_len);
            memcpy(tail->samples,
                   current->samples + current->start + (seg_end - tail_len - seg_start),
                   sizeof(int16_t) * tail_len);

            tail->start = 0;
            tail->length = tail_len;
            tail->parent_node = NULL;
            tail->child_count = 0;
            tail->parent_track = track;
            tail->next = next;
            tail->prev = NULL;

            if (next) next->prev = tail;
            else track->tail = tail;

            insert_before = tail;
            next = tail;
        }

        // 记录插入位置
        if (!insert_after) insert_after = prev;
        if (!insert_before) insert_before = next;

        // 从链表中删除当前节点
        if (prev && prev->next == current) prev->next = next;
        if (next && next->prev == current) next->prev = prev;
        if (track->head == current) track->head = next;
        if (track->tail == current) track->tail = prev;

        if (current->parent_node == NULL && current->child_count == 0) {
            free(current->samples);
        }
        free(current);

        current = next;
    }

    // 创建新 segment 存放写入内容
    struct node* new_seg = malloc(sizeof(struct node));
    new_seg->samples = malloc(sizeof(int16_t) * len);
    memcpy(new_seg->samples, src, sizeof(int16_t) * len);

    new_seg->start = 0;
    new_seg->length = len;
    new_seg->parent_node = NULL;
    new_seg->child_count = 0;
    new_seg->parent_track = track;
    new_seg->prev = insert_after;
    new_seg->next = insert_before;

    if (insert_after) insert_after->next = new_seg;
    else track->head = new_seg;

    if (insert_before) insert_before->prev = new_seg;
    else track->tail = new_seg;

    // 更新 length
    size_t new_end = pos + len;
    if (new_end > original_len)
        track->length = new_end;
    else
        track->length = original_len;
}




// Delete a range of elements from the track
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {
    if (!track || len == 0) return false;

    size_t original_len = tr_length(track);
    if (pos >= original_len || pos + len > original_len) return false;

    size_t skipped = 0;
    struct node* current = track->head;

    struct node* delete_start_prev = NULL;
    struct node* delete_end_next = NULL;

    // ✅ 第一次遍历 —— 检查是否有 parent segment（有 child_count > 0）
    while (current) {
        size_t seg_start = skipped;
        size_t seg_end = skipped + current->length;
        size_t del_start = pos;
        size_t del_end = pos + len;

        if (seg_end > del_start && seg_start < del_end) {
            if (current->child_count > 0) {
                return false;  // ❌ 不允许删除还在被引用的 segment
            }
        }

        skipped += current->length;
        current = current->next;
    }

    // ✅ 第二次遍历 —— 真正执行删除
    skipped = 0;
    current = track->head;

    while (current) {
        struct node* next = current->next;
        struct node* prev = current->prev;

        size_t seg_start = skipped;
        size_t seg_end = skipped + current->length;
        size_t del_start = pos;
        size_t del_end = pos + len;

        if (seg_end <= del_start || seg_start >= del_end) {
            skipped += current->length;
            current = next;
            continue;
        }

        // 完全保留左侧部分
        if (del_start > seg_start) {
            size_t keep_len = del_start - seg_start;

            struct node* front = malloc(sizeof(struct node));
            front->samples = malloc(sizeof(int16_t) * keep_len);
            memcpy(front->samples, current->samples + current->start, sizeof(int16_t) * keep_len);

            front->start = 0;
            front->length = keep_len;
            front->parent_node = NULL;
            front->child_count = 0;
            front->parent_track = track;

            front->prev = prev;
            front->next = NULL;

            if (prev) prev->next = front;
            else track->head = front;

            delete_start_prev = front;
            prev = front;
        } else {
            delete_start_prev = prev;
        }

        // 完全保留右侧部分
        if (del_end < seg_end) {
            size_t keep_len = seg_end - del_end;
            size_t offset = del_end - seg_start;

            struct node* tail = malloc(sizeof(struct node));
            tail->samples = malloc(sizeof(int16_t) * keep_len);
            memcpy(tail->samples,
                   current->samples + current->start + offset,
                   sizeof(int16_t) * keep_len);

            tail->start = 0;
            tail->length = keep_len;
            tail->parent_node = NULL;
            tail->child_count = 0;
            tail->parent_track = track;

            tail->prev = NULL;
            tail->next = next;

            if (next) next->prev = tail;
            else track->tail = tail;

            delete_end_next = tail;
            next = tail;
        } else {
            delete_end_next = next;
        }

        // 删除当前段
        if (prev && prev->next == current) prev->next = next;
        if (next && next->prev == current) next->prev = prev;
        if (track->head == current) track->head = next;
        if (track->tail == current) track->tail = prev;

        if (current->parent_node == NULL && current->child_count == 0) {
            free(current->samples);
        }
        free(current);

        skipped += current->length;
        current = next;
    }

    // 链接删除后留下的前后段
    if (delete_start_prev && delete_end_next) {
        delete_start_prev->next = delete_end_next;
        delete_end_next->prev = delete_start_prev;
    } else if (!delete_start_prev && delete_end_next) {
        track->head = delete_end_next;
        delete_end_next->prev = NULL;
    } else if (delete_start_prev && !delete_end_next) {
        track->tail = delete_start_prev;
        delete_start_prev->next = NULL;
    } else {
        track->head = NULL;
        track->tail = NULL;
    }

    track->length = original_len - len;
    return true;
}



// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad){
    return NULL;
}


/*
struct sound_seg {
    //TODO
    int16_t* samples; // To store the sample of buffer segment copied by tr_write
    size_t length; // Store how many samples has been stored by the track. Designed for tr_length
    size_t capacity; // To determine whether or not the track needs to be reallocaed when calling tr_write
};
*/



// Load a WAV file into buffer
void wav_load(const char* fname, int16_t* dest){
    FILE* file = fopen(fname, "rb");
    if (!file)
    {
        return;
    }

    fseek(file, 44, SEEK_SET); // 跳过 WAV 文件的 header

    // 每次读取一个 sample（int16_t），一直读到文件末尾
    size_t index = 0;
    while (fread(&dest[index], sizeof(int16_t), 1, file) == 1) {
        index++;
    }

    fclose(file);
}

// Create/write a WAV file from buffer
void wav_save(const char* fname, int16_t* src, size_t len){
    FILE* file = fopen(fname, "wb");

    uint8_t header[44] = {0};
    memcpy(&header[0], "RIFF", 4);
    uint32_t chunk_size = 36 + len * sizeof(int16_t);
    memcpy(&header[4], &chunk_size, 4);
    memcpy(&header[8], "WAVE", 4);

    memcpy(&header[12], "fmt ", 4);
    uint32_t subchunk1_size = 16;
    uint16_t audio_format = 1;
    uint16_t num_channels = 1;
    uint32_t sample_rate = 8000;
    uint16_t bits_per_sample = 16;
    uint16_t block_align = num_channels * bits_per_sample / 8;
    uint32_t byte_rate = sample_rate * block_align;

    memcpy(&header[16], &subchunk1_size, 4);
    memcpy(&header[20], &audio_format, 2);
    memcpy(&header[22], &num_channels, 2);
    memcpy(&header[24], &sample_rate, 4);
    memcpy(&header[28], &byte_rate, 4);
    memcpy(&header[32], &block_align, 2);
    memcpy(&header[34], &bits_per_sample, 2);

    memcpy(&header[36], "data", 4);
    uint32_t subchunk2_size = len * sizeof(int16_t);
    memcpy(&header[40], &subchunk2_size, 4);

    fwrite(header, sizeof(uint8_t), 44, file);
    fwrite(src, sizeof(int16_t), len, file);
    fclose(file);
}


/*
// Initialize a new sound_seg object
struct sound_seg* tr_init() {
    struct sound_seg* track = calloc(1,sizeof(struct sound_seg)); // Allocatt memory for sound_seg struct and initilize all fields to 0. Return a pointer to the sound_sed struct in the heap.

    if (!track) // Avoid return a null pointer
    {
        return NULL;
    }

    return track; //Return the pointer
}


// Destroy a sound_seg object and free all allocated memory
bool tr_destroy(struct sound_seg* obj) {
    if (!obj) // When track is NULL, nothing to free. Return false to tell user.
    {
        return false;
    }
    free(obj -> samples); // Free the memory of the samples in the heap.

    free(obj); // Free all things associated with the track
    
    return true;
}

*/

/*
// Return the length of the segment
size_t tr_length(struct sound_seg* seg) {
    return seg -> length;
}
*/


/*
// Read len elements from position pos into dest
void tr_read(struct sound_seg* track, int16_t* dest, size_t pos, size_t len) {
    if (!track || !dest)
    {
        return;
    }
    memcpy(dest,track -> samples + pos,len * sizeof(int16_t));
    
    return;
}
*/


/*
// Write len elements from src into position pos
void tr_write(struct sound_seg* track, int16_t* src, size_t pos, size_t len) {

    if (!track || !src) // Make sure that both track and src are not NULL
    {
        return;
    }

  
    if (pos + len > track -> capacity) // If wrtten content is larger than track's capacity, increase the capacity of the track
    {
        int16_t* new_samples = realloc(track->samples,sizeof(int16_t) * (pos + len));
        
        if (!new_samples) // Deal with the situation realloc fails when there is no more capacity to allocate to track
        {
            return;
        }

        track -> samples = new_samples; 
        track -> capacity = pos + len;
    }

    if (pos + len > track->length) // Update the length of the track
    {
        track->length = pos + len;
    }

    memcpy(track->samples + pos, src,sizeof(int16_t) * len);
}
*/

/*
// Delete a range of elements from the track
bool tr_delete_range(struct sound_seg* track, size_t pos, size_t len) {

    // If the track is NULL, delete operation fails.
    if (!track) 
    {
        return false;
    }

    // If the deletion range is over the length of the track, detele operation fails.
    if (pos + len > track->length)
    {
        return false;
    }

    // Copy the rest number of the samples to the part before deletion.
    memmove(track->samples + pos,
            track->samples + pos + len,
            (track->length - (pos + len)) * sizeof(int16_t));

    track->length = track->length - len;

    return true;
}


int64_t correlation(const int16_t* ad, const int16_t* piece, size_t len) {
    int64_t sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += (int64_t)ad[i] * (int64_t)piece[i];
    }
    return sum;
}

// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad){
    size_t ad_len = ad->length;

    int64_t self_corr = correlation(ad->samples, ad->samples, ad_len);
    if (self_corr == 0) {
        char* empty = malloc(1);
        empty[0] = '\0';
        return empty;
    }

    size_t i = 0;

    char* result = malloc(1);
    result[0] = '\0';
    size_t result_len = 0;
    size_t result_cap = 1;

    while (i <= target->length - ad_len) {
        int16_t* piece = malloc(sizeof(int16_t) * ad_len);
        memcpy(piece, target->samples + i, sizeof(int16_t) * ad_len);

        int64_t cross_corr = correlation(ad->samples, piece, ad_len);

        free(piece);

        double similarity = (double)cross_corr / self_corr;
        if (fabs(similarity) >= 0.95) {
            char string_1[32];
            int line_len = snprintf(string_1, sizeof(string_1), "%zu,%zu\n", i, i + ad_len - 1);

            if (result_len + line_len + 1 > result_cap) {
                result = realloc(result, result_len + line_len + 2); // ✅ 多 1 字节防越界
                result_cap = result_len + line_len + 2;
            }

            strcpy(result + result_len, string_1);
            result_len += line_len;

            i += ad_len;
        } else {
            i += 1;
        }
    }

    // ✅ 移除末尾多余换行符（最后的 '\n'）
    if (result_len > 0 && result[result_len - 1] == '\n') {
        result[result_len - 1] = '\0';
    }

    return result;
}

*/


void tr_insert(const struct sound_seg* src_track,
    struct sound_seg* dest_track,
    size_t destpos, size_t srcpos, size_t len) {
if (!src_track || !dest_track || len == 0) return;

// 1. 安全检查 srcpos + len 是否越界
if (srcpos + len > tr_length(src_track)) return;

// 2. 创建 child node 链表用于插入
struct node* insert_head = NULL;
struct node* insert_tail = NULL;

size_t skipped = 0;
struct node* current = src_track->head;
size_t inserted = 0;

// 遍历 src_track，定位 srcpos ~ srcpos+len 所在的段
while (current && inserted < len) {
size_t seg_len = current->length;
size_t seg_start = skipped;
size_t seg_end = skipped + seg_len;

if (srcpos < seg_end && srcpos + len > seg_start) {
 // 找到交叉范围
 size_t start_in_seg = (srcpos > seg_start) ? (srcpos - seg_start) : 0;
 size_t available = seg_len - start_in_seg;
 size_t needed = len - inserted;
 size_t copy_len = (available < needed) ? available : needed;

 // ⚠️ 安全检查要求：不能引用 child、不能引用 parent 的一部分
 if (current->parent_node || current->child_count > 0) {
     return; // ❌ 违反 REQ 5.1.1 - 5.1.5
 }

 // 创建 child node
 struct node* child = malloc(sizeof(struct node));
 child->samples = current->samples;  // 引用，不复制
 child->start = current->start + start_in_seg;
 child->length = copy_len;
 child->parent_node = (struct node*)current;
 child->child_count = 0;
 child->parent_track = dest_track;
 child->prev = NULL;
 child->next = NULL;

 // 更新 parent 的 child_count
 ((struct node*)current)->child_count++;

 // 加入链表
 if (!insert_head) {
     insert_head = child;
     insert_tail = child;
 } else {
     insert_tail->next = child;
     child->prev = insert_tail;
     insert_tail = child;
 }

 inserted += copy_len;
}

skipped += seg_len;
current = current->next;
}

if (!insert_head) return; // 如果没能构建插入段，直接退出

// 3. 插入到 dest_track 的 destpos 位置
skipped = 0;
current = dest_track->head;

while (current && skipped + current->length < destpos) {
skipped += current->length;
current = current->next;
}

// 插入点在某个段中间，需要拆分
if (current && skipped < destpos) {
size_t local_pos = destpos - skipped;

struct node* left = malloc(sizeof(struct node));
left->length = local_pos;
left->samples = malloc(sizeof(int16_t) * left->length);
memcpy(left->samples, current->samples + current->start, sizeof(int16_t) * left->length);
left->start = 0;
left->parent_node = NULL;
left->child_count = 0;
left->parent_track = dest_track;

struct node* right = malloc(sizeof(struct node));
right->length = current->length - local_pos;
right->samples = malloc(sizeof(int16_t) * right->length);
memcpy(right->samples,
    current->samples + current->start + local_pos,
    sizeof(int16_t) * right->length);
right->start = 0;
right->parent_node = NULL;
right->child_count = 0;
right->parent_track = dest_track;

// 连接 left → insert_head → insert_tail → right
left->next = insert_head;
insert_head->prev = left;

insert_tail->next = right;
right->prev = insert_tail;

left->prev = current->prev;
if (left->prev) left->prev->next = left;
else dest_track->head = left;

right->next = current->next;
if (right->next) right->next->prev = right;
else dest_track->tail = right;

// 释放 current
if (current->parent_node == NULL && current->child_count == 0) {
 free(current->samples);
}
free(current);
} else {
// 插入在 current 前或尾部
struct node* prev = current ? current->prev : dest_track->tail;

if (prev) prev->next = insert_head;
else dest_track->head = insert_head;
insert_head->prev = prev;

if (current) current->prev = insert_tail;
else dest_track->tail = insert_tail;
insert_tail->next = current;
}

// 更新长度
if (destpos > dest_track->length)
dest_track->length = destpos + len;
else
dest_track->length += len;
}

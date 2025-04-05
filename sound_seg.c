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







// Delete a range of elements from the track
bool tr_delete_range(struct sound_seg *track, size_t start_pos, size_t length) {
    if (!track || length == 0) return false;
    if (start_pos + length > tr_length(track)) return false;

    struct node *current = track->head;
    size_t skipped = 0;

    while (current && skipped < start_pos + length) {
        size_t seg_start = skipped;
        size_t seg_end = skipped + current->length;
        struct node *next = current->next;

        if (seg_end <= start_pos || seg_start >= start_pos + length) {
            skipped += current->length;
            current = next;
            continue;
        }

        size_t del_from = (start_pos > seg_start) ? start_pos - seg_start : 0;
        size_t del_to = (seg_end > start_pos + length) ? start_pos + length - seg_start : current->length;

        if (del_from == 0 && del_to == current->length) {
            // Entire node needs to be deleted
            if (current->prev) current->prev->next = current->next;
            else track->head = current->next;

            if (current->next) current->next->prev = current->prev;
            else track->tail = current->prev;

            track->length -= current->length;

            if (current->parent_node == NULL && current->child_count == 0) {
                free(current->samples);
            }
            free(current);
        } else {
            // Partial delete within a node
            size_t keep_len = current->length - (del_to - del_from);
            int16_t *new_samples = malloc(sizeof(int16_t) * keep_len);
            if (!new_samples) return false;

            memcpy(new_samples, current->samples + current->start, del_from * sizeof(int16_t));
            memcpy(new_samples + del_from,
                   current->samples + current->start + del_to,
                   (current->length - del_to) * sizeof(int16_t));

            if (current->parent_node == NULL && current->child_count == 0) {
                free(current->samples);
            }

            current->samples = new_samples;
            current->start = 0;
            track->length -= (del_to - del_from);
            current->length = keep_len;
        }

        skipped = seg_end;  // move to next segment
        current = next;
    }

    return true;
}



// Returns a string containing <start>,<end> ad pairs in target
char* tr_identify(struct sound_seg* target, struct sound_seg* ad) {
    size_t target_len = tr_length(target);
    size_t ad_len = tr_length(ad);

    if (target_len == 0 || ad_len == 0 || ad_len > target_len) {
        return strdup("");  // 空字符串，表示没有匹配
    }

    // Step 1: 读取样本到缓冲区
    int16_t* target_buf = malloc(sizeof(int16_t) * target_len);
    int16_t* ad_buf = malloc(sizeof(int16_t) * ad_len);
    if (!target_buf || !ad_buf) {
        free(target_buf);
        free(ad_buf);
        return strdup("");
    }

    tr_read(target, target_buf, 0, target_len);
    tr_read(ad, ad_buf, 0, ad_len);

    // Step 2: 计算 ad 的自相关参考值
    double ref = 0.0;
    for (size_t i = 0; i < ad_len; ++i) {
        ref += (double)ad_buf[i] * (double)ad_buf[i];
    }

    if (ref == 0.0) {
        free(target_buf);
        free(ad_buf);
        return strdup("");
    }

    // Step 3: 为结果字符串分配内存
    size_t max_matches = target_len / ad_len + 2;
    char* result = malloc(32 * max_matches);
    if (!result) {
        free(target_buf);
        free(ad_buf);
        return strdup("");
    }
    result[0] = '\0';  // 初始化为空字符串

    // Step 4: 滑动窗口进行 cross-correlation
    for (size_t i = 0; i <= target_len - ad_len; ++i) {
        double corr = 0.0;
        for (size_t j = 0; j < ad_len; ++j) {
            corr += (double)target_buf[i + j] * (double)ad_buf[j];
        }

        double similarity = corr / ref;

        if (similarity >= 0.95) {
            char line[32];
            snprintf(line, sizeof(line), "%zu,%zu\n", i, i + ad_len - 1);
            strcat(result, line);
            i += ad_len - 1;  // 避免重叠匹配
        }
    }

    free(target_buf);
    free(ad_buf);

    // Step 5: 去掉最后一个多余的换行符（如果存在）
    size_t len = strlen(result);
    if (len > 0 && result[len - 1] == '\n') {
        result[len - 1] = '\0';
    }

    return result;
}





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


void tr_write(struct sound_seg* track, int16_t buf[], size_t pos, size_t len) {
    if (track == NULL || len == 0) return;

    size_t skipped = 0;
    struct node* current = track->head;

    // Step 1: 找到写入起点
    while (current && skipped + current->length <= pos) {
        skipped += current->length;
        current = current->next;
    }

    size_t offset = pos - skipped;
    size_t written = 0;

    // Step 2: 写入已有 segment 中能覆盖的部分
    while (current && written < len) {
        size_t space = current->length - offset;
        size_t to_write = (len - written < space) ? (len - written) : space;

        int16_t* target = current->samples + current->start + offset;

        // 写入当前段
        memcpy(target, buf + written, to_write * sizeof(int16_t));

        // ✅ 同步 parent 的样本（如果当前是 child）
        if (current->parent_node) {
            memcpy(
                current->parent_node->samples + current->start,
                buf + written,
                to_write * sizeof(int16_t)
            );
        }

        written += to_write;
        current = current->next;
        offset = 0;
    }

    // Step 3: 写入超出部分，创建新 node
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

        track->length += len - written;
    }
}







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
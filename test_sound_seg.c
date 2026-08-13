#include "identify.h"
#include "sound_seg.h"
#include "wav_load_save.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect_track(struct sound_seg *track, const int16_t *expected,
                         size_t length)
{
    int16_t *actual = malloc(length * sizeof(*actual));

    assert(actual != NULL || length == 0);
    assert(tr_length(track) == length);
    if (length != 0) {
        tr_read(track, actual, 0, length);
        assert(memcmp(actual, expected, length * sizeof(*actual)) == 0);
    }
    free(actual);
}

static void test_basic_operations(void)
{
    struct sound_seg *track = tr_init();
    int16_t original[] = {1, 2, 3, 4, 5};
    int16_t replacement[] = {8, 9};
    int16_t after_write[] = {1, 8, 9, 4, 5};
    int16_t after_delete[] = {1, 8, 5};

    assert(track != NULL);
    tr_write(track, original, 0, 5);
    expect_track(track, original, 5);
    tr_write(track, replacement, 1, 2);
    expect_track(track, after_write, 5);
    assert(tr_delete_range(track, 2, 2));
    expect_track(track, after_delete, 3);
    assert(tr_destroy(track));
}

static void test_shared_insert(void)
{
    struct sound_seg *parent = tr_init();
    struct sound_seg *child = tr_init();
    int16_t parent_data[] = {1, 2, 3, 4, 5};
    int16_t child_data[] = {10, 20};
    int16_t inserted[] = {10, 2, 3, 20};
    int16_t changed_child[] = {10, 2, 99, 20};
    int16_t changed_parent[] = {1, 2, 99, 4, 5};
    int16_t value = 99;

    assert(parent != NULL && child != NULL);
    tr_write(parent, parent_data, 0, 5);
    tr_write(child, child_data, 0, 2);
    tr_insert(parent, child, 1, 1, 2);
    expect_track(child, inserted, 4);

    /* The source is a parent and cannot yet be deleted. */
    assert(!tr_delete_range(parent, 1, 1));

    /* A write through the child must be visible through the parent. */
    tr_write(child, &value, 2, 1);
    expect_track(child, changed_child, 4);
    expect_track(parent, changed_parent, 5);

    /* Deleting the children releases the corresponding parents. */
    assert(tr_delete_range(child, 1, 2));
    assert(tr_delete_range(parent, 1, 2));
    assert(tr_destroy(child));
    assert(tr_destroy(parent));
}

static void test_self_insert(void)
{
    struct sound_seg *track = tr_init();
    int16_t original[] = {1, 2, 3, 4};
    int16_t expected[] = {1, 2, 2, 3, 3, 4};

    assert(track != NULL);
    tr_write(track, original, 0, 4);
    tr_insert(track, track, 2, 1, 2);
    expect_track(track, expected, 6);
    assert(tr_destroy(track));
}

static void test_identify(void)
{
    struct sound_seg *target = tr_init();
    struct sound_seg *ad = tr_init();
    int16_t target_data[] = {0, 1, 2, 3, 0, 1, 2, 3};
    int16_t ad_data[] = {1, 2, 3};
    char *matches;

    assert(target != NULL && ad != NULL);
    tr_write(target, target_data, 0, 8);
    tr_write(ad, ad_data, 0, 3);
    matches = tr_identify(target, ad);
    assert(matches != NULL);
    assert(strcmp(matches, "1,3\n5,7") == 0);
    free(matches);
    assert(tr_destroy(target));
    assert(tr_destroy(ad));
}

static void test_wav_round_trip(void)
{
    const char *path = "/tmp/comp2017_a1_test.wav";
    int16_t original[] = {-32768, -5, 0, 5, 32767};
    int16_t loaded[5] = {0};

    wav_save(path, original, 5);
    wav_load(path, loaded);
    assert(memcmp(original, loaded, sizeof(original)) == 0);
    assert(remove(path) == 0);
}

int main(void)
{
    test_basic_operations();
    test_shared_insert();
    test_self_insert();
    test_identify();
    test_wav_round_trip();
    puts("All tests passed.");
    return 0;
}

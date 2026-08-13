CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -fPIC

sound_seg.o: sound_seg.c sound_seg.h wav_load_save.c wav_load_save.h identify.c identify.h
	$(CC) $(CFLAGS) -c sound_seg.c -o sound_seg_t.o
	$(CC) $(CFLAGS) -c wav_load_save.c -o wav_load_save.o
	$(CC) $(CFLAGS) -c identify.c -o identify.o
	$(CC) -r sound_seg_t.o wav_load_save.o identify.o -o sound_seg.o

clean:
	rm -f sound_seg.o sound_seg_t.o wav_load_save.o identify.o test_sound_seg
	rm -rf test_sound_seg.dSYM

test: test_sound_seg
	./test_sound_seg

test_sound_seg: test_sound_seg.c sound_seg.c sound_seg.h wav_load_save.c wav_load_save.h identify.c identify.h
	$(CC) $(CFLAGS) -g test_sound_seg.c sound_seg.c wav_load_save.c identify.c -o test_sound_seg

test-asan:
	$(CC) -std=c11 -Wall -Wextra -Werror -pedantic -g -fsanitize=address,undefined test_sound_seg.c sound_seg.c wav_load_save.c identify.c -o test_sound_seg
	./test_sound_seg

.PHONY: clean test test-asan

CC = gcc
CFLAGS = -Wall -fPIC -c

OBJS = sound_seg.o wav_load_save.o

all: sound_seg.o

sound_seg.o: sound_seg.c wav_load_save.c wav_load_save.h
	$(CC) $(CFLAGS) wav_load_save.c -o wav_load_save.o
	$(CC) $(CFLAGS) sound_seg.c -o sound_seg.o
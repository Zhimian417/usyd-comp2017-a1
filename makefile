CC = gcc
CFLAGS = -Wall -fPIC
LDFLAGS = -shared
OBJS = sound_seg.o wav_load_save.o

all: sound_seg.so

sound_seg.so: $(OBJS)
	$(CC) $(LDFLAGS) -o sound_seg.so $(OBJS)

sound_seg.o: sound_seg.c wav_load_save.h
	$(CC) $(CFLAGS) -c sound_seg.c -o sound_seg.o

wav_load_save.o: wav_load_save.c wav_load_save.h
	$(CC) $(CFLAGS) -c wav_load_save.c -o wav_load_save.o

clean:
	rm -f *.o *.so
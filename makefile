CC = gcc
LD = ld
CFLAGS = -Wall -Wextra -std=c99 -fPIC
OBJS = track.o wav_load_save.o basic_operation.o identity.o

sound_seg.o: $(OBJS)
	$(LD) -r -o sound_seg.o $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o sound_seg.o

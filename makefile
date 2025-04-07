CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -fPIC
OBJ = track.o wav_load_save.o basic_operation.o identity.o

sound_seg.o: $(OBJ)
	ld -r -o sound_seg.o $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o sound_seg.o

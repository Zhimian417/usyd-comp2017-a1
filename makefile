CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -fPIC
OBJS = track.o wav_load_save.o basic_operation.o identity.o

sound_seg.o: $(OBJS)
	ar rcs sound_seg.o $(OBJS)
	ranlib sound_seg.o  # 添加这一行，生成符号索引 ✅

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o sound_seg.o

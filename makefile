CC = gcc
CFLAGS = -Wall -Werror -fPIC -std=c99

OBJS = basic_operation.o identity.o load_save.o

sound_seg.o: sound_seg.c $(OBJS)
	$(CC) $(CFLAGS) -c sound_seg.c -o sound_seg.o

basic_operation.o: basic_operation.c basic_operation.h
	$(CC) $(CFLAGS) -c basic_operation.c

identity.o: identity.c identity.h
	$(CC) $(CFLAGS) -c identity.c

load_save.o: load_save.c load_save.h
	$(CC) $(CFLAGS) -c load_save.c

sound_seg.so: sound_seg.o $(OBJS)
	$(CC) $(CFLAGS) -shared -o sound_seg.so sound_seg.o $(OBJS)

clean:
	rm -f *.o *.so

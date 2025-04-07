# Compiler and flags
CC = gcc
CFLAGS = -Wall -Werror -fPIC -std=c99

# Object files
OBJS = basic_operation.o identity.o load_save.o track.o

# Rule to build the main object file
sound_seg.o: sound_seg.c
	$(CC) $(CFLAGS) -c sound_seg.c -o sound_seg.o

# Rules to build component object files
basic_operation.o: basic_operation.c basic_operation.h track.h
	$(CC) $(CFLAGS) -c basic_operation.c -o basic_operation.o

identity.o: identity.c identity.h
	$(CC) $(CFLAGS) -c identity.c -o identity.o

load_save.o: load_save.c load_save.h
	$(CC) $(CFLAGS) -c load_save.c -o load_save.o

track.o: track.c track.h
	$(CC) $(CFLAGS) -c track.c -o track.o

# Final shared library
sound_seg.so: sound_seg.o $(OBJS)
	$(CC) $(CFLAGS) -shared -o sound_seg.so sound_seg.o $(OBJS)

# Clean up
clean:
	rm -f *.o *.so
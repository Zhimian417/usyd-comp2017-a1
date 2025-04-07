# Compiler and flags
CC = gcc
CFLAGS = -Wall -Werror -fPIC -std=c99 -fvisibility=default

# Object files
OBJS = track.o basic_operation.o identity.o load_save.o sound_seg.o

# Default target
all: sound_seg.so

# Compile object files
track.o: track.c track.h
	$(CC) $(CFLAGS) -c track.c -o track.o

basic_operation.o: basic_operation.c basic_operation.h track.h
	$(CC) $(CFLAGS) -c basic_operation.c -o basic_operation.o

identity.o: identity.c identity.h basic_operation.h track.h
	$(CC) $(CFLAGS) -c identity.c -o identity.o

load_save.o: load_save.c load_save.h
	$(CC) $(CFLAGS) -c load_save.c -o load_save.o

sound_seg.o: sound_seg.c
	$(CC) $(CFLAGS) -c sound_seg.c -o sound_seg.o

# Build shared library
sound_seg.so: $(OBJS)
	$(CC) $(CFLAGS) -shared -o sound_seg.so $(OBJS)

# Clean build artifacts
clean:
	rm -f *.o *.so

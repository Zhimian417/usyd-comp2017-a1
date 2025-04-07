sound_seg.o: basic_operation.o identity.o track.o wav_load_save.o
	gcc -r -o sound_seg.o basic_operation.o identity.o track.o wav_load_save.o

basic_operation.o: basic_operation.c basic_operation.h
	gcc -Wall -fPIC -c basic_operation.c -o basic_operation.o

identity.o: identity.c identity.h
	gcc -Wall -fPIC -c identity.c -o identity.o

track.o: track.c track.h
	gcc -Wall -fPIC -c track.c -o track.o

wav_load_save.o: wav_load_save.c wav_load_save.h
	gcc -Wall -fPIC -c wav_load_save.c -o wav_load_save.o

clean:
	rm -f *.o
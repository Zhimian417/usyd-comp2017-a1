sound_seg.o: sound_seg.c wav_load_save.c identify.c
	gcc -Wall -fPIC -c sound_seg.c -o sound_seg_t.o
	gcc -Wall -fPIC -c wav_load_save.c -o wav_load_save.o
	gcc -Wall -fPIC -c identify.c -o identify.o
	gcc -Wall -fPIC -r sound_seg_t.o wav_load_save.o identify.o -o sound_seg.o

clean:
	rm -f sound_seg.o sound_seg_t.o wav_load_save.o identify.o
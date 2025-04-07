sound_seg.o: sound_seg.c wav_load_save.c
	gcc -Wall -fPIC -c sound_seg.c -o sound_seg.o
	gcc -Wall -fPIC -c wav_load_save.c -o wav_load_save.o
	ld -r sound_seg.o wav_load_save.o -o sound_seg.o
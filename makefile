sound_seg.o: sound_seg.c wav_load_save.c
	gcc -Wall -fPIC -c sound_seg.c wav_load_save.c -o sound_seg.o
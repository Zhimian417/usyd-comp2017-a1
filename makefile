CFLAGS = -Wall -fPIC

sound_seg.o: sound_seg.c wav_load_save.c
	gcc $(CFLAGS) -c sound_seg.c -o sound_seg_.o
	gcc $(CFLAGS) -c wav_load_save.c -o wav_load_save.o
	gcc $(CFLAGS) -r sound_seg_.o wav_load_save.o -o sound_seg.o
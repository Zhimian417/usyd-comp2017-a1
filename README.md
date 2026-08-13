# Audio Editor Backend with Shared Memory Model

A low-level audio editing backend implemented in **C**, supporting WAV file manipulation, track editing, advertisement detection, and shared-memory audio insertion.

This project focuses on systems programming concepts including dynamic memory management, linked data structures, shared backing stores, signal processing, and efficient manipulation of audio samples.

## Features

- Load and save PCM WAV audio files
- Create and manage dynamic audio tracks
- Read and write arbitrary ranges of audio samples
- Delete segments from audio tracks
- Insert audio segments between tracks
- Shared backing store for inserted audio
- Parent-child relationships between shared audio segments
- Advertisement detection using cross-correlation
- Dynamic memory management in C
- Makefile-based compilation

## Audio Track Operations

Audio tracks are represented using a custom `sound_seg` data structure.

The backend supports operations including:

- `tr_init()` – create a new audio track
- `tr_destroy()` – release a track and its associated memory
- `tr_length()` – retrieve the number of samples in a track
- `tr_read()` – read samples from a track
- `tr_write()` – write or overwrite samples
- `tr_delete_range()` – remove a range of samples
- `tr_insert()` – insert part of one track into another

## Shared Backing Store

A key component of the project is the shared backing-store model used for audio insertion.

Rather than duplicating audio samples during an insertion, inserted segments can reference the same underlying data as the source track. This creates parent-child relationships between audio segments and reduces unnecessary data duplication.

Changes made to shared samples can therefore propagate between related tracks while maintaining their logical positions after insertions and deletions.

This required careful management of:

- Shared memory ownership
- Parent-child relationships
- Dynamic track structures
- Insertions and deletions
- Memory deallocation

## Advertisement Detection

The project implements audio pattern matching using **cross-correlation**.

A known advertisement track can be compared against a target audio track to locate matching regions within the waveform.

The implementation computes the similarity between the advertisement and sections of the target audio, allowing multiple non-overlapping occurrences to be identified.

## WAV Processing

The backend supports loading and saving mono PCM WAV files.

Audio samples are represented as 16-bit signed integers and can be transferred between WAV files, buffers, and internal audio tracks.

## Project Structure

```text
.
├── identify.c
├── identify.h
├── sound_seg.c
├── sound_seg.h
├── wav_load_save.c
├── wav_load_save.h
├── test_sound_seg.c
└── makefile
```

### Main Components

**`sound_seg.c` / `sound_seg.h`**  
Core audio track data structures and editing operations.

**`identify.c` / `identify.h`**  
Audio pattern matching and advertisement identification using cross-correlation.

**`wav_load_save.c` / `wav_load_save.h`**  
WAV file loading and saving functionality.

**`test_sound_seg.c`**  
Tests for audio track operations and memory behaviour.

## Building

The project can be compiled using `make`.

```bash
make sound_seg.o
```

The implementation is written in standard C and uses dynamic memory management without external libraries.

## Key Concepts Demonstrated

- C programming
- Systems programming
- Dynamic memory allocation
- Pointer and memory management
- Linked data structures
- Shared backing stores
- Audio sample manipulation
- Cross-correlation
- Algorithm design
- Modular software design

## About

Developed as part of **COMP2017 – Systems Programming** at the University of Sydney.

The project demonstrates low-level memory management and data-structure design through the implementation of an audio editing backend where multiple tracks can efficiently share underlying audio data.

/*
 Description: Data structure and I/O of audio file
 Created: 24 Dec, 2026
 */


#ifndef AUDIO_H
#define AUDIO_H

#include <stddef.h>
#include <stdint.h>

typedef struct{
    float *samples;
    size_t frames;
    uint32_t channels;
    double sampleRate;
} AudioData;

typedef struct Player Player;       // Forward Declaration

int AudioLoad(const char* path, AudioData* audio);
void AudioFree(AudioData* data);

int AudioPlay(const AudioData* audio);

#endif

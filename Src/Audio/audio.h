/*
 Description: Data structure and I/O of audio file
 Created: 24 Dec, 2026
 */


#ifndef AUDIO_H
#define AUDIO_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct{
    float *samples;
    size_t frames;
    uint32_t channels;
    double sampleRate;
} AudioData;

typedef struct Player Player;       // Forward Declaration

typedef enum{
    PLAYER_PLAYING,
    PLAYER_DRAINING,
    PLAYER_PAUSED,
    PLAYER_FINISHED,
    PLAYER_ERROR
} PlayerState;

int AudioLoad(const char* path, AudioData* audio);
void AudioFree(AudioData* data);

Player* PlayerInit(const AudioData* audio);
int PlayerClose(Player* state);

int PlayerPause(Player* state);
int PlayerResume(Player* state);
int PlayerSeek(Player* player, double targetTime);

PlayerState PlayerGetState(Player* state);
int PlayerGetPosition(Player* state, double* seconds);

int PlayerSetGain(Player* player, float gain_dB);
int PlayerSetBitDepth(Player* player, unsigned bits);
int PlayerSetDither(Player* player, bool enabled);
int PlayerSetDistortion(Player* player, float a2, float a3);
int PlayerSetEQ(Player* player, double f0, double Q, double gain_dB);
int PlayerEQEnable(Player* player, bool enabled);

int PlayerGetLeveldBFS(const Player* player, float* peak, float* rms);

#endif

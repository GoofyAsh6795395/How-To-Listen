// Description: main.c
// Created: 23 Dec, 2026

#include <stdio.h>
#include <time.h>
#include <CoreFoundation/CoreFoundation.h>
#include "Audio/audio.h"
#include "DSP/dsp.h"

int main(int argc, const char* argv[]){
    AudioData audio = {0};
    int result;
    
    result = AudioLoad(argv[1], &audio);
    if(result != 0){
        return 1;
    }
    
    Player* player = PlayerInit(&audio);
    
    if(player == NULL){
        AudioFree(&audio);
        return 1;
    }
    
    printf("Player started.\n");
    
    PlayerState state;

    double position = 0.0;
    double duration = audio.frames / audio.sampleRate;

    float peakDBFS;
    float rmsDBFS;
    
    int stage = 0;
    
    const struct timespec tick = {.tv_sec = 0, .tv_nsec = 10000000L};
    
    while(1){
        nanosleep(&tick, NULL);

        state = PlayerGetState(player);

        if(state == PLAYER_FINISHED || state == PLAYER_ERROR){
            break;
        }

        if(PlayerGetPosition(player, &position) != 0){
            continue;
        }

        if(stage == 0 && position >= 3.0){

            if(PlayerSetGain(player, -10.0f) != 0){
                state = PLAYER_ERROR;
                break;
            }

            printf("\nGain: -10 dB\n");
            stage = 1;
        }

        else if(stage == 1 && position >= 6.0){

            if(PlayerSetGain(player, 0.0f) != 0){
                state = PLAYER_ERROR;
                break;
            }

            printf("\nGain: 0 dB\n");
            stage = 2;
        }

        int levelResult = PlayerGetLeveldBFS(
            player,
            &peakDBFS,
            &rmsDBFS
        );

        printf("\rTime: %7.2f / %7.2f s",
               position, duration);

        if(levelResult == 0){

            printf("    Peak: %7.2f dBFS    RMS: %7.2f dBFS",
                   peakDBFS, rmsDBFS);
        }

        fflush(stdout);
    }
    
    printf("\n");
    printf("Player finished.\n");
    
    result = PlayerClose(player);     // Close the player
    AudioFree(&audio);              // Destroy the audio data.
    
    if(result != 0 || state == PLAYER_ERROR){
        return 1;
    }else{
        return 0;
    }
}

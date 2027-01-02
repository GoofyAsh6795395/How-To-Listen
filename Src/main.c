// Description: main.c
// Created: 23 Dec, 2026

#include <stdio.h>
#include <time.h>
#include "Audio/audio.h"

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
    
    int lastStage = -1;
    
    static const float settings[6][3] = {
        {0.0f,  0.0f, -12.00f},
        {0.25f, 0.0f, -12.00f},
        {0.0f, -1.0f, -10.89f},

        {0.0f,  0.0f, -12.00f},
        {0.25f, 0.0f, -12.00f},
        {0.0f, -1.0f, -11.18f}
    };
    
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

        int stage = position < 18.0 ?
                    (int)(position / 3.0) : 0;

        if(stage != lastStage){

            const float* row = settings[stage];

            if(PlayerSetGain(player, row[2]) != 0 ||
               PlayerSetDistortion(player, row[0], row[1]) != 0){

                state = PLAYER_ERROR;
                break;
            }

            lastStage = stage;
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
        
    result = PlayerClose(player);       // Close the player
    AudioFree(&audio);                  // Destroy the audio data.
    
    if(result != 0 || state == PLAYER_ERROR){
        return 1;
    }else{
        return 0;
    }
}

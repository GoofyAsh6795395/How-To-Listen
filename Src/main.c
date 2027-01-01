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
    
    bool lastEQ = false;
    bool lastAlt = false;
    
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

        bool eqOn = position >= 6.0;

        if(eqOn != lastEQ){

            if(PlayerEQEnable(player, eqOn) != 0){
                state = PLAYER_ERROR;
                break;
            }

            lastEQ = eqOn;
        }

        bool alt = position >= 12.0 && position < 18.0;

        if(alt != lastAlt){

            int rc;

            if(alt){

                rc = PlayerSetEQ(
                    player, 2000.0, 2.0, -12.0
                );

            }else{

                rc = PlayerSetEQ(
                    player, 250.0, 1.0, -12.0
                );
            }

            if(rc == 1){
                state = PLAYER_ERROR;
                break;
            }

            if(rc == 0){
                lastAlt = alt;
            }

        }
        
        
        const unsigned pattern[] = {0, 24, 8, 4};

        unsigned stage = position < 48.0 ?
                         (unsigned)(position / 6.0) : 8;

        unsigned bits = pattern[stage % 4];
        bool dither = stage >= 1 && stage <= 3;
        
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

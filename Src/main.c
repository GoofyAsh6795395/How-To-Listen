// Description: main.c
// Created: 23 Dec, 2026

#include <stdio.h>
#include <stdbool.h>
#include <CoreFoundation/CoreFoundation.h>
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
    
    CFAbsoluteTime startTime = CFAbsoluteTimeGetCurrent();
    bool resumed = false;
    bool seeked = false;
    
    double position = 0.0;
    double duration = audio.frames / audio.sampleRate;
    
    int stage = 0;
    
    while(1){
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        
        state = PlayerGetState(player);
        if(state == PLAYER_FINISHED || state == PLAYER_ERROR){
            break;
        }
        
        double elapsed =
            CFAbsoluteTimeGetCurrent() - startTime;

        if(stage == 0 && elapsed >= 3.0){

            if(PlayerSetGain(player, -10.0f) != 0){
                state = PLAYER_ERROR;
                break;
            }

            printf("\nGain: -12 dB\n");

            stage = 1;
        }

        else if(stage == 1 && elapsed >= 6.0){

            if(PlayerSetGain(player, 0.0f) != 0){
                state = PLAYER_ERROR;
                break;
            }

            printf("\nGain: 0 dB\n");

            stage = 2;
        }
        
        if(PlayerGetPosition(player, &position) == 0){
            printf("\rTime: %7.2f / %7.2f s", position, duration);
            fflush(stdout);
        }
        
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

// Description: main.c
// Created: 23 Dec, 2026

#include <stdio.h>
#include <stdbool.h>
#include "Audio/audio.h"
#include <CoreFoundation/CoreFoundation.h>


int main(int argc, const char* argv[]){
    AudioData audio = {0};
    int result;
    
    result = AudioLoad(argv[1], &audio);
    if(result != 0){
        return 1;
    }
    
    Player* player = PlayerStart(&audio);
    
    if(player == NULL){
        AudioFree(&audio);
        return 1;
    }
    
    printf("Player started.\n");
    
    PlayerState state;
    
    CFAbsoluteTime startTime = CFAbsoluteTimeGetCurrent();
    bool resumed = false;
    
    while(1){
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);
        
        state = PlayerGetState(player);
        if(state == PLAYER_FINISHED || state == PLAYER_ERROR){
            break;
        }
        
        double elapsed = CFAbsoluteTimeGetCurrent() - startTime;

        if(elapsed >= 3.0 && state == PLAYER_PLAYING &&
           resumed == false){

            if(PlayerPause(player) != 0){
                state = PLAYER_ERROR;
                break;
            }

            printf("Paused.\n");
        }else if(elapsed >= 5.0 && state == PLAYER_PAUSED){
            if(PlayerResume(player) != 0){
                state = PLAYER_ERROR;
                break;
            }

            resumed = true;

            printf("Resumed.\n");
        }else if(elapsed >= 8.0){
            printf("Stopping.\n");
            break;
        }
    }
    
    printf("Player finished.\n");
    
    result = PlayerClose(player);     // Close the player
    AudioFree(&audio);              // Destroy the audio data.
    
    if(result != 0 || state == PLAYER_ERROR){
        return 1;
    }else{
        return 0;
    }
}

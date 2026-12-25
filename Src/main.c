// Description: main.c
// Created: 23 Dec, 2026

#include <stdio.h>
#include "Audio/audio.h"

int main(int argc, const char* argv[]){
    AudioData audio = {0};
    int result = 0;
    
    result = AudioLoad(argv[1], &audio);
    if(result == 0){
        result = AudioPlay(&audio);
    }else{
        return 1;
    }
    
    AudioFree(&audio);
    return result;
}

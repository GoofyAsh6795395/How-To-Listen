#include <stdio.h>
#include "Audio/audio.h"

int main(int argc, const char* argv[]){
    AudioData audio = {0};
    if(AudioLoad(argv[1], &audio) != 0){
        return 1;
    }
    
    printf("Sample rate: %.0f Hz\n", audio.sampleRate);
    printf("Channels: %u\n", audio.channels);
    printf("Frames: %zu\n", audio.frames);
    
    AudioFree(&audio);
    return 0;
}

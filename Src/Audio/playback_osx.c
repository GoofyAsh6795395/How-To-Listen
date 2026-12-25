// Description: Audio Playback functions
// Created: 24 Dec, 2026
// Reference: https://developer.apple.com/documentation/audiotoolbox/audioqueueoutputcallback?language=objc

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <CoreFoundation/CoreFoundation.h>
#include <AudioToolbox/AudioToolbox.h>
#include "audio.h"

#define BUFFER_FRAMES 4096      // Buffer size
#define BUFFER_COUNT 3          // Reusable buffers

struct Player{
    const AudioData* audio;     // Audio pointer
    AudioQueueRef queue;        // Reference to Core Audio playing queue
    size_t nextFrame;           // Index of next frame
    bool stopping;
    OSStatus error;
};

static OSStatus FillBuffer(Player* state, AudioQueueRef queue, AudioQueueBufferRef buffer){
    // Copy the audio from memory to buffer
    const AudioData* audio = (*state).audio;
    
    size_t frames = ((*audio).frames - (*state).nextFrame > BUFFER_FRAMES) ? BUFFER_FRAMES : (*audio).frames - (*state).nextFrame;
    
    size_t bytes = frames * (*audio).channels * sizeof(float);
    memcpy((*buffer).mAudioData, (*audio).samples + (*state).nextFrame * (*audio).channels, bytes);
    (*buffer).mAudioDataByteSize = (UInt32)bytes;
    
    OSStatus status = AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
    if(status == noErr){
        (*state).nextFrame += frames;
    }
    
    return status;
}

static void Playback_callback(void* userData, AudioQueueRef queue, AudioQueueBufferRef buffer){
    Player* state = userData;
    
    if((*state).error != noErr || (*state).stopping == true){
        return;
    }
    if((*state).nextFrame >= (*(*state).audio).frames){
        (*state).stopping = true;
        (*state).error = AudioQueueStop(queue, false);  // Stop
        return;
    }
    
    (*state).error = FillBuffer(state, queue, buffer);
}

int AudioPlay(const AudioData* audio){
    AudioStreamBasicDescription format = {0};       // ASBD
    
    format.mSampleRate = audio->sampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagsNativeFloatPacked;
    format.mChannelsPerFrame = audio->channels;
    format.mBitsPerChannel = 32;
    format.mFramesPerPacket = 1;
    
    format.mBytesPerFrame = sizeof(float) * (*audio).channels;
    format.mBytesPerPacket = format.mBytesPerFrame;
    
    // Initialise state
    Player* state = calloc(1, sizeof(Player));
    if(state == NULL){
        free(state);
        return 1;
    }
    
    (*state).audio = audio;
    
    OSStatus status = AudioQueueNewOutput(&format, Playback_callback, state, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode, 0, &((*state).queue));
    
    if(status != noErr){
        return 1;
    }
    
    // Allocate and prefill buffers
    for(int i = 0; i < BUFFER_COUNT; i++){
        AudioQueueBufferRef buffer;
        
        status = AudioQueueAllocateBuffer((*state).queue, BUFFER_FRAMES * format.mBytesPerFrame, &buffer);
        if(status != noErr){
            break;
        }
        
        if((*state).nextFrame < (*audio).frames){
            status = FillBuffer(state, (*state).queue, buffer);
            if(status != noErr){
                break;
            }
        }
    }
    
    // Start playing
    if(status == noErr){
        status = AudioQueueStart((*state).queue, NULL);
    }
    
    // Wait until playback is finished
    while(status == noErr){
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.05, false);     // Event loop
        status = (*state).error;
        
        if(status != noErr){
            break;
        }
        
        // Wait until all queues are cleaned
        if((*state).stopping == true){
            UInt32 running = 0;
            UInt32 size = sizeof(running);
            
            status = AudioQueueGetProperty((*state).queue, kAudioQueueProperty_IsRunning, &running, &size);
            
            if(status != noErr || running == 0){
                break;
            }
        }
    }
    
    // Free().
    OSStatus dispose = AudioQueueDispose((*state).queue, true);
    free(state);
    
    if(status != noErr || dispose != noErr){
        return 1;
    }
    return 0;
}


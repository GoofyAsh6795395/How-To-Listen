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
    
    size_t startFrame;
    size_t nextFrame;           // Index of next frame
    
    PlayerState status;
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
    
    if((*state).status == PLAYER_DRAINING || (*state).status == PLAYER_FINISHED || (*state).status == PLAYER_ERROR){
        return;
    }
    if((*state).nextFrame >= (*(*state).audio).frames){
        (*state).status = PLAYER_DRAINING;
        
        (*state).error = AudioQueueStop(queue, false);  // Stop
        if((*state).error != noErr){
            (*state).status = PLAYER_ERROR;
        }
        return;
    }
    
    (*state).error = FillBuffer(state, queue, buffer);
    if((*state).error != noErr){
        (*state).status = PLAYER_ERROR;
    }
    
}

int PlayerClose(Player* state){
    (*state).status = PLAYER_FINISHED;       // Stop callback first, then free.
    
    OSStatus status = AudioQueueDispose((*state).queue, true);
    free(state);
    
    if(status != noErr){
        return 1;
    }
    return 0;
}


Player* PlayerStart(const AudioData* audio){
    AudioStreamBasicDescription format = {0};       // ASBD
    
    format.mSampleRate = audio->sampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagsNativeFloatPacked;
    format.mChannelsPerFrame = audio->channels;
    format.mBitsPerChannel = 32;
    format.mFramesPerPacket = 1;
    
    format.mBytesPerFrame = sizeof(float) * (*audio).channels;
    format.mBytesPerPacket = format.mBytesPerFrame;
    
    // Initialise
    Player* state = calloc(1, sizeof(Player));
    if(state == NULL){
        return NULL;
    }
    
    (*state).audio = audio;
    
    OSStatus status = AudioQueueNewOutput(&format, Playback_callback, state, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode, 0, &((*state).queue));
    
    if(status != noErr){
        return NULL;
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
        (*state).status = PLAYER_PLAYING;
        status = AudioQueueStart((*state).queue, NULL);
    }
    
    if(status != noErr){
        PlayerClose(state);
        return NULL;
    }
    
    return state;
}

PlayerState PlayerGetState(Player* state){
    if(state == NULL){
        return PLAYER_ERROR;
    }
    
    if((*state).status != PLAYER_DRAINING){
        return (*state).status;
    }
    
    // Check in deatil for "PLAYER_DRAINING"
    UInt32 running = 0;
    UInt32 size = sizeof(running);
    
    OSStatus status = AudioQueueGetProperty((*state).queue, kAudioQueueProperty_IsRunning, &running, &size);
    
    if(status != noErr){
        (*state).error = status;
        (*state).status = PLAYER_ERROR;
        return PLAYER_ERROR;
    }
    
    if(running != 0){
        return PLAYER_DRAINING;
    }
    
    return PLAYER_FINISHED;
}

int PlayerPause(Player* state){
    if(PlayerGetState(state) == PLAYER_PLAYING){
        OSStatus status = AudioQueuePause((*state).queue);
        if(status != noErr){
            (*state).error = status;
            (*state).status = PLAYER_ERROR;
            return 1;
        }
        
        (*state).status = PLAYER_PAUSED;
        return 0;
    }else{
        return 1;
    }
}

int PlayerResume(Player* state){
    if(PlayerGetState(state) == PLAYER_PAUSED){
        OSStatus status = AudioQueueStart((*state).queue, NULL);
        if(status != noErr){
            (*state).error = status;
            (*state).status = PLAYER_ERROR;
            return 1;
        }
        
        (*state).status = PLAYER_PLAYING;
        return 0;
    }else{
        return 1;
    }
}

int PlayerGetPosition(Player* state, double* seconds){
    if((*state).status == PLAYER_ERROR){
        return 1;
    }
    
    const AudioData* audio = (*state).audio;
    
    // Position is total length when finished
    if((*state).status == PLAYER_FINISHED){
        *seconds = (*audio).frames / (*audio).sampleRate;
        return 0;
    }
    
    AudioTimeStamp timestamp = {0};
    
    OSStatus status = AudioQueueGetCurrentTime((*state).queue, NULL, &timestamp, NULL);
    if(status != noErr || (timestamp.mFlags & kAudioTimeStampSampleTimeValid) == 0){
        return 1;
    }
    
    double queueFrame = timestamp.mSampleTime >= 0.0 ? timestamp.mSampleTime : 0.0;
    double currentFrame = ((*state).startFrame + queueFrame);
    currentFrame = currentFrame <= (*audio).frames ? currentFrame : (*audio).frames;
    
    *seconds = currentFrame / (*audio).sampleRate;
    
    return 0;
}


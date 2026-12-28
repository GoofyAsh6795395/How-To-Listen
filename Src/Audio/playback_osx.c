// Description: Manage the player and queue involved in playback,
// Created: 24 Dec, 2026
// Reference: https://developer.apple.com/documentation/audiotoolbox/audioqueueoutputcallback?language=objc

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>
#include <CoreFoundation/CoreFoundation.h>
#include <AudioToolbox/AudioToolbox.h>
#include "audio.h"
#include "../DSP/dsp.h"

#define BUFFER_FRAMES 4096      // Buffer size
#define BUFFER_COUNT 3          // Reusable buffers

struct Player{
    const AudioData* audio;     // Audio pointer
    AudioQueueRef queue;        // Reference to Core Audio playing queue
    
    size_t startFrame;
    size_t nextFrame;           // Index of next frame
    
    PlayerState status;
    OSStatus error;
    
    DSPContext dsp;
};


static OSStatus FillBuffer(Player* player, AudioQueueRef queue, AudioQueueBufferRef buffer){
    // Copy the audio from memory to buffer
    const AudioData* audio = (*player).audio;
    
    size_t frames = ((*audio).frames - (*player).nextFrame > BUFFER_FRAMES) ? BUFFER_FRAMES : (*audio).frames - (*player).nextFrame;
    
    // Parameters for DSP initialisation
    size_t count = frames * (*audio).channels;
    size_t bytes = count * sizeof(float);
    
    const float* input = (*audio).samples + (*player).nextFrame * (*audio).channels;
    float* output = (*buffer).mAudioData;           // Output buffer provided by CoreAudio
    
    DSPProcess(&(*player).dsp, input, output, frames);
    
    // Enqueue buffer
    (*buffer).mAudioDataByteSize = (UInt32)bytes;
    OSStatus status = AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
    if(status == noErr){
        (*player).nextFrame += frames;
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


static int DestroyQueue(Player* player){
    // Won't free player, just destory queue
    
    if((*player).queue == NULL){
        // When the queue is destoryed more than once.
        return 0;
    }
    
    (*player).status = PLAYER_FINISHED;
    OSStatus status = AudioQueueDispose((*player).queue, true);
    
    (*player).queue = NULL;      // Remove the previous reference
    
    if(status != noErr){
        (*player).error = status;
        (*player).status = PLAYER_ERROR;
        return 1;
    }
    return 0;
}


static int InitQueue(Player* player){
    const AudioData* audio = (*player).audio;
    
    AudioStreamBasicDescription format = {0};       // ASBD, as the input of QueueNewOutput func
    
    format.mSampleRate = audio->sampleRate;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagsNativeFloatPacked;
    format.mChannelsPerFrame = audio->channels;
    format.mBitsPerChannel = 32;
    format.mFramesPerPacket = 1;
    
    format.mBytesPerFrame = sizeof(float) * (*audio).channels;
    format.mBytesPerPacket = format.mBytesPerFrame;
    
    OSStatus status = AudioQueueNewOutput(&format, Playback_callback, player, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode, 0, &((*player).queue));
    
    if(status != noErr){
        (*player).queue = NULL;
        (*player).error = status;
        (*player).status = PLAYER_ERROR;
        return 1;
    }
    
    // Start from the specified position rather than a fixed origin
    (*player).nextFrame = (*player).startFrame;
    
    // Allocate and prefill buffers
    for(int i = 0; i < BUFFER_COUNT; i++){
        AudioQueueBufferRef buffer;
        
        status = AudioQueueAllocateBuffer((*player).queue, BUFFER_FRAMES * format.mBytesPerFrame, &buffer);
        if(status != noErr){
            break;
        }
        
        if((*player).nextFrame < (*audio).frames){
            status = FillBuffer(player, (*player).queue, buffer);
            if(status != noErr){
                break;
            }
        }
    }
    
    // Start playing
    if(status == noErr){
        (*player).status = PLAYER_PLAYING;
        status = AudioQueueStart((*player).queue, NULL);
    }
    
    if(status != noErr){
        if(DestroyQueue(player) != 0){
            return 1;
        }
        
        (*player).error = status;
        (*player).status = PLAYER_ERROR;
        return 1;
    }
    
    return 0;
}


Player* PlayerInit(const AudioData* audio){
    // Allocate memory with audio info
    Player* state = calloc(1, sizeof(Player));
    if(state == NULL){
        return NULL;
    }
    
    (*state).audio = audio;
    (*state).startFrame = 0;
    
    // Initialise DSPs
    int result = DSPInit(&(*state).dsp, (*audio).sampleRate, (*audio).channels);
    if(result != 0){
        free(state);
        return NULL;
    }
    
    // Start a queue
    result = InitQueue(state);
    
    if(result != 0){
        free(state);
        return NULL;
    }
    return state;
}


int PlayerSeek(Player* player, double targetTime){
    if(player == NULL || !isfinite(targetTime) || targetTime < 0){
        return 1;
    }
    
    const AudioData* audio = (*player).audio;
    
    double duration = (*audio).frames / (*audio).sampleRate;
    
    if(targetTime > duration){
        return 1;
    }
    
    // Get status first, and preserve the status after creating a new queue
    PlayerState status = (*player).status;
    
    size_t targetFrame;         // Convert index in second into indices in frame
    targetFrame = (targetTime == duration) ?  (*audio).frames : (size_t)(targetTime * (*audio).sampleRate);
    
    // Destroy the old queue
    if(DestroyQueue(player) != 0){
        return 1;
    }
    
    (*player).startFrame = targetFrame;
    (*player).nextFrame = targetFrame;
    
    // Jump to the end of music?
    if(targetFrame >= (*audio).frames){
        (*player).status = PLAYER_FINISHED;
        return 0;
    }
    
    if(status == PLAYER_PAUSED){
        (*player).status = PLAYER_PAUSED;
        return 0;
    }
    
    return InitQueue(player);
}


int PlayerClose(Player* player){
    int result = DestroyQueue(player);
    free(player);
    return result;
}


PlayerState PlayerGetState(Player* player){
    if(player == NULL){
        return PLAYER_ERROR;
    }
    
    if((*player).status != PLAYER_DRAINING){
        return (*player).status;
    }
    
    // Check in deatil for "PLAYER_DRAINING"
    UInt32 running = 0;
    UInt32 size = sizeof(running);
    
    OSStatus status = AudioQueueGetProperty((*player).queue, kAudioQueueProperty_IsRunning, &running, &size);
    
    if(status != noErr){
        (*player).error = status;
        (*player).status = PLAYER_ERROR;
        return PLAYER_ERROR;
    }
    
    if(running != 0){
        return PLAYER_DRAINING;
    }
    
    (*player).status = PLAYER_FINISHED;
    return PLAYER_FINISHED;
}


int PlayerPause(Player* player){
    if(PlayerGetState(player) == PLAYER_PLAYING){
        OSStatus status = AudioQueuePause((*player).queue);
        if(status != noErr){
            (*player).error = status;
            (*player).status = PLAYER_ERROR;
            return 1;
        }
        
        (*player).status = PLAYER_PAUSED;
        return 0;
    }else{
        return 1;
    }
}


int PlayerResume(Player* player){
    if(PlayerGetState(player) != PLAYER_PAUSED){
        return 1;
    }
    
    if((*player).queue == NULL){
        // It means the old queue is destroyed by seeking when paused.
        // Just play from start.
        return InitQueue(player);
    }
    
    OSStatus status = AudioQueueStart((*player).queue, NULL);
    if(status != noErr){
        (*player).error = status;
        (*player).status = PLAYER_ERROR;
        return 1;
    }
    
    (*player).status = PLAYER_PLAYING;
    return 0;
}


int PlayerGetPosition(Player* player, double* time){
    // *time is an output parameter.
    if((*player).status == PLAYER_ERROR){
        return 1;
    }
    
    const AudioData* audio = (*player).audio;
    
    // Position is total length when finished
    if((*player).status == PLAYER_FINISHED){
        *time = (*audio).frames / (*audio).sampleRate;
        return 0;
    }
    
    if((*player).status == PLAYER_PAUSED && (*player).queue == NULL){
        // It means the old queue is destroyed by seeking when paused.
        // Just return the current time.
        
        *time = (*player).startFrame / (*audio).sampleRate;
        return 0;
    }
    
    AudioTimeStamp timestamp = {0};
    
    OSStatus status = AudioQueueGetCurrentTime((*player).queue, NULL, &timestamp, NULL);
    if(status != noErr || (timestamp.mFlags & kAudioTimeStampSampleTimeValid) == 0){
        return 1;
    }
    
    double queueFrame = timestamp.mSampleTime >= 0.0 ? timestamp.mSampleTime : 0.0;
    double currentFrame = ((*player).startFrame + queueFrame);
    currentFrame = currentFrame <= (*audio).frames ? currentFrame : (*audio).frames;
    
    *time = currentFrame / (*audio).sampleRate;
    
    return 0;
}

int PlayerSetGain(Player* player, float gain_dB){
    if(player == NULL || !isfinite(gain_dB)){
        return 1;
    }
    return DSPSetGain(&(*player).dsp, gain_dB);
}

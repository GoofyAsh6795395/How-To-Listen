// Description: Audio I/O
// Created: 22 Dec, 2026

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <CoreFoundation/CoreFoundation.h>
#include <AudioToolbox/AudioToolbox.h>

#include "audio.h"

int AudioLoad(const char* path, AudioData *audio){
    // CFURLRef: Reference to URL objects in Core Foundation
    // ExtAudioFileRef: Reference to audio file
    // OSStatus: API return value
    
    // Read files
    CFURLRef url = CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path, strlen(path), 0);
    ExtAudioFileRef file = NULL;
    OSStatus status = ExtAudioFileOpenURL(url, &file);
    CFRelease(url);
    
    // Get info.
    AudioStreamBasicDescription format = {0};       // ASBD
    UInt32 size = sizeof(format);
    status = ExtAudioFileGetProperty(file, kExtAudioFileProperty_FileDataFormat, &size, &format);
    if (status != noErr){
        ExtAudioFileDispose(file);
        return 1;
    }
    
    SInt64 frames = 0;
    size = sizeof(UInt64);
    ExtAudioFileGetProperty(file, kExtAudioFileProperty_FileLengthFrames, &size, &frames);
    double duration = frames/format.mSampleRate;
    
    printf("Sample rate: %.0f Hz\n", format.mSampleRate);
    printf("Channels: %u\n", format.mChannelsPerFrame);
    printf("Bits per channel: %u\n", format.mBitsPerChannel);
    printf("Bytes per frame: %u\n", format.mBytesPerFrame);
    printf("Frames per packet: %u\n", format.mFramesPerPacket);
    printf("Duration %f\n", duration);
    
    // Convert to desired format.
    AudioStreamBasicDescription client = {0};
    client.mSampleRate = format.mSampleRate;
    client.mFormatID = kAudioFormatLinearPCM;
    client.mFormatFlags = kAudioFormatFlagsNativeFloatPacked;
    client.mChannelsPerFrame = format.mChannelsPerFrame;
    client.mBitsPerChannel = 32;
    client.mFramesPerPacket = 1;
    
    client.mBytesPerFrame = sizeof(float) * client.mChannelsPerFrame;
    client.mBytesPerPacket = client.mBytesPerFrame;
    
    status = ExtAudioFileSetProperty(file, kExtAudioFileProperty_ClientDataFormat, sizeof(client), &client);
    if (status != noErr){
        ExtAudioFileDispose(file);
        return 1;
    }
    
    // Write to buffer.
    UInt32 channels = client.mChannelsPerFrame;
    float* samples = malloc((size_t)frames * channels * sizeof(float));
    if(samples == NULL){
        ExtAudioFileDispose(file);
        return 1;
    }
    
    AudioBufferList buffer = {0};
    buffer.mNumberBuffers = 1;
    buffer.mBuffers[0].mNumberChannels = channels;
    
    size_t frameRead = 0;
    
    while(frameRead < (size_t)frames){
        UInt32 frameCount;
        if(((size_t)frames - frameRead) > 4096){
            frameCount = 4096;
        }else{
            frameCount = (size_t)frames - frameRead;
        }   // Segment of at most 4096
        
        buffer.mBuffers[0].mDataByteSize = frameCount * client.mBytesPerFrame;
        buffer.mBuffers[0].mData = samples + frameRead * channels;
        
        status = ExtAudioFileRead(file, &frameCount, &buffer);
        if(status != noErr){
            free(samples);
            ExtAudioFileDispose(file);
            return 1;
        }
        
        if(frameCount == 0){
            break;
        }
        frameRead += frameCount;
    }
    
    printf("frames read: %zu\n", frameRead);
    
    ExtAudioFileDispose(file);      // clc
    
    (*audio).samples = samples;
    (*audio).frames = frameRead;
    (*audio).channels = channels;
    (*audio).sampleRate = client.mSampleRate;
    
    return 0;
}

void AudioFree(AudioData *audio){
    free((*audio).samples);
    *audio = (AudioData){0};    // Avoid hanging
}

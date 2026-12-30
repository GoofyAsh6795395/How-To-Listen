// Description: A set of cross-platform DSP logic
// Created: 28 Dec, 2026

#include <math.h>
#include <stdio.h>
#include "dsp.h"

#define RAMP_TIME 5.0       // In millisecond

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels){
    if(dsp == NULL || !isfinite(sampleRate) || sampleRate <= 0.0 || channels == 0){
        return 1;
    }
    
    (*dsp).sampleRate = sampleRate;
    (*dsp).channels = channels;
    atomic_init(&(*dsp).requestedGain, 1.0f);
    atomic_init(&(*dsp).requestedQuantScale, 0.0f);
    atomic_init(&(*dsp).requestedDither, false);
    
    DSPLevel silence = {0};
    atomic_init(&(*dsp).latestLevel, silence);      // Becuase it contains two members
    (*dsp).ditherState = 0;
    
    // Check whether lock-free operation is supported by target platform
    (*dsp).meterEnabled = atomic_is_lock_free(&(*dsp).latestLevel);
    
    SmoothSetTarget(&(*dsp).gain, 1.0f, 0);
    return 0;
}


int DSPSetGain(DSPContext* dsp, float gain_dB){
    if(dsp == NULL || isnan(gain_dB) || gain_dB > 0.0f){
        return 1;
    }
    
    // Convert dB to lin.
    float gain = (gain_dB == -INFINITY) ? 0.0f : powf(10.0f, gain_dB / 20.0f);
    if(!isfinite(gain)){
        return 1;
    }
    
    atomic_store_explicit(&(*dsp).requestedGain, gain, memory_order_relaxed);
    return 0;
}


int DSPSetBitDepth(DSPContext* dsp, unsigned bits){
    // 0 means turning off this process
    if(dsp == NULL || (bits != 0 && (bits < 2 || bits > 24))){
        // Allowed range for quantScale
        return 1;
    }
    
    float scale = 0.0f;
    if(bits != 0){
        scale = ldexpf(1.0f, (int)bits -1);     // scale = 2^(bits -1)
    }
    
    atomic_store_explicit(&(*dsp).requestedQuantScale, scale, memory_order_relaxed);
    return 0;
}


int DSPSetDither(DSPContext* dsp, bool enabled){
    if(dsp == NULL){
        return 1;
    }
    atomic_store_explicit(&(*dsp).requestedDither, enabled, memory_order_relaxed);
    return 0;
}


static double DitherTPDF(uint64_t* state){
    // Generate random number based on Splitmix64 method
    // Refer to: https://prng.di.unimi.it/splitmix.c
    
    *state += UINT64_C(0x9e3779b97f4a7c15);
    uint64_t z = *state;
    
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    z ^= z >> 31;
    
    double a = (uint32_t)(z >> 32);
    double b = (uint32_t)z;
    
    return (a-b) / 4294967296.0;        // Normalise
}


static void DSPQuantize(DSPContext* dsp, const float* input, float* output, size_t count, float scale){
    bool ditherEnabled = atomic_load_explicit(&(*dsp).requestedDither, memory_order_relaxed);
    
    const float step = 1.0f / scale;
    const float min = -scale;
    const float max = scale - 1.0f;
    
    for(size_t i = 0; i < count; i++){
        double quant = (double)input[i] * scale;
        
        if(ditherEnabled == true){
            quant += DitherTPDF(&(*dsp).ditherState);
        }
        
        float code = roundf(quant);             // Quantisation coding
        code = code < min ? min : code;
        code = code > max ? max : code;
        output[i] = (float)(code * step);       // Convert to range [-1, 1]
    }
    
}


void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames){
    // Read the requested param at the beginning
    float requested = atomic_load_explicit(&(*dsp).requestedGain, memory_order_relaxed);
    float scale = atomic_load_explicit(&(*dsp).requestedQuantScale, memory_order_relaxed);
    
    if(requested != (*dsp).gain.target){
        // New gain is specified.
        size_t rampFrames = (size_t)((*dsp).sampleRate * RAMP_TIME / 1000.0 + 0.5);
        SmoothSetTarget(&(*dsp).gain, requested, rampFrames);
    }
    
    size_t count = frames * (*dsp).channels;
    
    const float* source = input;    // Unified var that correspondingly points to in/output
    
    if(scale != 0.0f){
        DSPQuantize(dsp, input, output, count, scale);
        source = output;
    }
    
    DSPGain(source, output, frames, (*dsp).channels, &(*dsp).gain);
    
    if((*dsp).meterEnabled == true){
        DSPLevel level = DSPMeasure(output, count);     // Measure
        
        // Publish to main thread
        atomic_store_explicit(&(*dsp).latestLevel, level, memory_order_relaxed);
    }
}


static float todBFS(float amplitude){
    if(amplitude == 0.0f){
        return -INFINITY;
    }
    return 20.0f * log10f(amplitude);
}


int DSPGetLeveldBFS(const DSPContext* dsp, float* peak, float* rms){
    if(dsp == NULL || (*dsp).meterEnabled == false){
        return 1;
    }
    
    DSPLevel level = atomic_load_explicit(&(*dsp).latestLevel, memory_order_relaxed);
    *peak = todBFS(level.peak);
    *rms = todBFS(level.rms);
    
    return 0;
}

// Description: A set of cross-platform DSP logic
// Created: 28 Dec, 2026

#include <math.h>
#include <stdio.h>
#include "dsp.h"

#define RAMP_TIME 10.0       // In millisecond

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels){
    if(!isfinite(sampleRate) || sampleRate <= 0.0 || channels == 0){
        return 1;
    }
    
    (*dsp).sampleRate = sampleRate;
    (*dsp).channels = channels;
    atomic_init(&(*dsp).requestedGain, 1.0f);
    
    SmoothSetTarget(&(*dsp).gain, 1.0f, 0);
    return 0;
}


int DSPSetGain(DSPContext* dsp, float gain_dB){
    if(dsp == NULL || !isfinite(gain_dB)){
        return 1;
    }
    
    // Convert dB to lin.
    float gain = powf(10.0f, gain_dB / 20.0f);
    if(!isfinite(gain)){
        return 1;
    }
    
    atomic_store_explicit(&(*dsp).requestedGain, gain, memory_order_relaxed);
    return 0;
}


void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames){
    // Read the requested param at the beginning
    float requested = atomic_load_explicit(&(*dsp).requestedGain, memory_order_relaxed);
    if(requested != (*dsp).gain.target){
        // New gain is specified.
        size_t rampFrames = (size_t)((*dsp).sampleRate * RAMP_TIME / 1000.0 + 0.5);
        SmoothSetTarget(&(*dsp).gain, requested, rampFrames);
    }
    
    DSPGain(input, output, frames, (*dsp).channels, &(*dsp).gain);
}

// Description: A set of cross-platform DSP logic
// Created: 28 Dec, 2026

#include <math.h>
#include "dsp.h"

#define RAMP_TIME 3000.0       // In millisecond

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels){
    if(!isfinite(sampleRate) || sampleRate <= 0.0 || channels == 0){
        return 1;
    }
    *dsp = (DSPContext){.sampleRate = sampleRate, .channels = channels};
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
    
    size_t rampFrames = (size_t)((*dsp).sampleRate * RAMP_TIME / 1000.0 + 0.5);
    SmoothSetTarget(&(*dsp).gain, gain, rampFrames);
    
    return 0;
}


void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames){
    DSPGain(input, output, frames, (*dsp).channels, &(*dsp).gain);
}

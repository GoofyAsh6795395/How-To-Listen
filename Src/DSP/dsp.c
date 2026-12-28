// Description: A set of cross-platform DSP logic
// Created: 28 Dec, 2026

#include <math.h>
#include "dsp.h"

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
    
    float gain = powf(10.0f, gain_dB / 20.0f);
    if(!isfinite(gain)){
        return 1;
    }
    
    SmoothSetTarget(&(*dsp).gain, gain, 0);
    return 0;
}


int DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames){
    DSPGain(input, output, frames, (*dsp).channels, &(*dsp).gain);
    return 0;
}

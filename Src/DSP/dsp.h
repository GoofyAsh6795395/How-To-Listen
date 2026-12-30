#ifndef DSP_H
#define DSP_H

#include <stddef.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <stdint.h>
#include "smooth.h"

typedef struct{
    float peak;
    float rms;
} DSPLevel;

typedef struct{
    double sampleRate;
    size_t channels;
    
    // Cross thread parameters
    _Atomic(float) requestedGain;
    _Atomic(float) requestedQuantScale;
    atomic_bool requestedDither;
    
    // Only visable to audio thread
    Smooth gain;
    _Atomic(DSPLevel) latestLevel;
    uint64_t ditherState;
    
    bool meterEnabled;
} DSPContext;

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels);
int DSPSetGain(DSPContext* dsp, float gain_dB);
void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames);

// Linear gain, convert to dB once before execution
void DSPGain(const float* input, float* output, size_t frames, size_t channels, Smooth* gain);

DSPLevel DSPMeasure(const float* samples, size_t sampleCount);

int DSPGetLeveldBFS(const DSPContext* dsp, float* peak, float* rms);

int DSPSetBitDepth(DSPContext* dsp, unsigned bits);

int DSPSetDither(DSPContext* dsp, bool enabled);

#endif

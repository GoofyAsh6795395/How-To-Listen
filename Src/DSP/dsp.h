#ifndef DSP_H
#define DSP_H

#include <stddef.h>
#include <stdbool.h>
#include <stdatomic.h>
#include "smooth.h"

typedef struct{
    float peak;
    float rms;
} DSPLevel;

typedef struct{
    double sampleRate;
    size_t channels;
    
    _Atomic(float) requestedGain;       // Cross-thread gain param.
    _Atomic(float) requestedQuantScale; // Requested quantalisation stepsize
    
    Smooth gain;                        // Only visable to processing unit
    
    _Atomic(DSPLevel) latestLevel;      // From audio thread to main thread
    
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

#endif

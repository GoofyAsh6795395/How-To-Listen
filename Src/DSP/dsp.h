#ifndef DSP_H
#define DSP_H

#include <stddef.h>
#include "smooth.h"

typedef struct{
    double sampleRate;
    size_t channels;
    Smooth gain;
} DSPContext;

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels);
int DSPSetGain(DSPContext* dsp, float gain_dB);
void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames);

// Linear gain, convert to dB once before execution
void DSPGain(const float* input, float* output, size_t frames, size_t channels, Smooth* gain);

#endif

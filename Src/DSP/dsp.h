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

typedef struct EQFilter EQFilter;
// An opaque is declared to support different implementations based on building target

typedef struct{
    float a2;   // 2nd order nonlinear coefficient
    float a3;   // 3rd ...
} DistortionParams;

typedef struct{
    _Atomic(DistortionParams) requested;    // Submitted by main thread
    
    Smooth second;
    Smooth third;
    
    // Estimation of DC component
    double alpha;
    double (*mean)[2];
} DistortionState;

typedef struct{
    // Metadata
    double sampleRate;
    size_t channels;
    size_t rampFrames;
    
    // Cross thread parameters
    _Atomic(float) requestedGain;
    _Atomic(float) requestedQuantScale;
    atomic_bool requestedDither;
    atomic_bool requestedEQ;
    atomic_bool eqPending;
    
    // EQs
    EQFilter* eq;
    EQFilter* eq2;
    float* eqScratch;       // Temporary space for filter switching
    
    // Only visable to audio thread
    Smooth eqOn;
    Smooth eqSwap;          // Smooth variable for EQ change
    Smooth gain;
    _Atomic(DSPLevel) latestLevel;
    uint64_t ditherState;
    bool meterEnabled;
    DistortionState distortion;
} DSPContext;

int DSPInit(DSPContext* dsp, double sampleRate, size_t channels);
void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames);
void DSPFree(DSPContext* dsp);

// Linear gain, convert to dB once before execution
void DSPGain(const float* input, float* output, size_t frames, size_t channels, Smooth* gain);

int DSPSetGain(DSPContext* dsp, float gain_dB);
int DSPSetBitDepth(DSPContext* dsp, unsigned bits);
int DSPSetDither(DSPContext* dsp, bool enabled);
int DSPSetEQ(DSPContext* dsp, double f0, double Q, double gain_dB);
void DSPReset(DSPContext* dsp);
int DSPSetDistortion(DSPContext* dsp, float a2, float a3);

// Measurement
DSPLevel DSPMeasure(const float* samples, size_t sampleCount);
int DSPGetLeveldBFS(const DSPContext* dsp, float* peak, float* rms);

// EQ
int EQEnable(DSPContext* dsp, bool enabled);
EQFilter* EQCreate(size_t channels, const double coefficients[5]);
void EQApply(EQFilter* eq, const float* input, float* output, size_t frames);
void EQReset(EQFilter* eq);
void EQDestroy(EQFilter* eq);

#endif

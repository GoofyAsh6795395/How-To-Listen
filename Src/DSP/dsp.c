// Description: A set of cross-platform DSP logic
// Created: 28 Dec, 2026

#include <math.h>
#include <stdio.h>
#include "dsp.h"

#define RAMP_TIME 5.0       // In millisecond
#define pi 3.141592653589793

static EQFilter* CreatePeakEQ(double fs, size_t channels, double f0, double Q, double gain_dB){
    // Refer to: https://www.w3.org/TR/audio-eq-cookbook/
    
    if(!(f0 > 0.0 && f0 < fs * 0.5 && Q > 0.0)){
        // Centre frequency should be within Nyquist freq.
        return NULL;
    }
    
    const double omega = 2 * pi * f0 / fs;
    const double A = pow(10.0, gain_dB / 40.0);
    const double alpha = sin(omega) / (2.0 * Q);
    const double a0 = 1.0 + alpha / A;
    
    const double coefficients[5] = {
        (1.0 + alpha * A) / a0,
        -2.0 * cos(omega) / a0,
        (1.0 - alpha * A) / a0,
        -2.0 * cos(omega) / a0,
        (1.0 - alpha / A) / a0
    };
    return EQCreate(channels, coefficients);
}


int DSPInit(DSPContext* dsp, double sampleRate, size_t channels){
    if(dsp == NULL || !isfinite(sampleRate) || sampleRate <= 0.0 || channels == 0){
        return 1;
    }
    
    (*dsp).sampleRate = sampleRate;
    (*dsp).channels = channels;
    atomic_init(&(*dsp).requestedGain, 1.0f);
    atomic_init(&(*dsp).requestedQuantScale, 0.0f);
    atomic_init(&(*dsp).requestedDither, false);
    atomic_init(&(*dsp).requestedEQ, false);
    
    SmoothSetTarget(&(*dsp).eqMix, 0.0f, 0);
    (*dsp).eq = CreatePeakEQ(sampleRate, channels, 250.0, 1.0, -6.0);
    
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
        
        float code = round(quant);             // Quantisation coding
        code = code < min ? min : code;
        code = code > max ? max : code;
        output[i] = (float)(code * step);       // Convert to range [-1, 1]
    }
    
}

int EQEnable(DSPContext* dsp, bool enabled){
    if(dsp == NULL){
        return 1;
    }
    
    atomic_store_explicit(&(*dsp).requestedEQ, enabled, memory_order_relaxed);
    return 0;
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


static const float* Crossfade(const float* dry, float* wet, size_t frames, size_t channels, Smooth* mix){
    // Dry: raw; Wet: processed
    SmoothSegment segment = SmoothProcess(mix, frames);
    
    if(segment.frames == 0){    // Finish switching
        return (*mix).now == 0.0f ? dry : wet;
    }
    
    for(size_t count = 0; count < frames; count++){
        // Calculate the mixing ratio as the smooth target
        float ratio = count < segment.frames ? segment.start + (float)count * segment.step : (*mix).now;
        
        for(size_t ch = 0; ch < channels; ch++){
            size_t index = count * channels + ch;
            wet[index] = (1.0f - ratio) * dry[index] + ratio * wet[index];
        }
    }
    return wet;
}

void DSPProcess(DSPContext* dsp, const float* input, float* output, size_t frames){
    size_t count = frames * (*dsp).channels;
    
    // Read the requested param at the beginning
    float gain = atomic_load_explicit(&(*dsp).requestedGain, memory_order_relaxed);
    float scale = atomic_load_explicit(&(*dsp).requestedQuantScale, memory_order_relaxed);
    bool eqEnabled = atomic_load_explicit(&(*dsp).requestedEQ, memory_order_relaxed);
    
    size_t rampFrames = (size_t)((*dsp).sampleRate * RAMP_TIME / 1000.0 + 0.5);
    
    SmoothSetTarget(&(*dsp).gain, gain, rampFrames);
    SmoothSetTarget(&(*dsp).eqMix, eqEnabled ? 1.0f : 0.0f, rampFrames);
    
    // 1. EQ
    EQApply((*dsp).eq, input, output, frames);
    
    // 2. Crossfade: // Use an unified var that correspondingly points to in/output
    const float* source = Crossfade(input, output, frames, (*dsp).channels, &(*dsp).eqMix);

    // 3. Quantise and dither
    if(scale != 0.0f){
        DSPQuantize(dsp, source, output, count, scale);
        source = output;
    }
    
    // 4. Gain adjust
    DSPGain(source, output, frames, (*dsp).channels, &(*dsp).gain);
    
    // 5. Measure output level
    if((*dsp).meterEnabled == true){
        DSPLevel level = DSPMeasure(output, count);     // Measure
        
        // Publish to main thread
        atomic_store_explicit(&(*dsp).latestLevel, level, memory_order_relaxed);
    }
}

void DSPFree(DSPContext* dsp){
    EQDestroy((*dsp).eq);
    (*dsp).eq = NULL;
}

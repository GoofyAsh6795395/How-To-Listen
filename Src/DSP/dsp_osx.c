#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#pragma clang diagnostic ignored "-Wmacro-redefined"

#pragma clang diagnostic pop

#include <Accelerate/Accelerate.h>
#include <stdlib.h>
#include <string.h>
#include "dsp.h"

struct EQFilter{
    // Definition on Apple Platforms
    vDSP_biquad_Setup setup;    // Filter object in vDSP
    size_t channels;
    float delay[][4];           // Delayed signal for each channel
};

void DSPGain(const float* input, float* output, size_t frames, size_t channels, Smooth* gain){
    
    // Retrieve the transition info
    SmoothSegment segment = SmoothProcess(gain, frames);
    
    if(segment.frames > 0){
        // Audio requires smooth action
        vDSP_Stride stride = (vDSP_Stride)channels;
        for(size_t ch = 0; ch < channels; ch++){
            float start = segment.start;
            vDSP_vrampmul(input + ch, stride, &start, &segment.step, output + ch, stride, (vDSP_Length)segment.frames);
        }
    }
    
    if(segment.frames < frames){
        // Some audio doesn't need smooth
        size_t offset = segment.frames * channels;              // Finished
        size_t count = (frames - segment.frames) * channels;    // Left
        
        // Exert fixed gain to the left audio
        vDSP_vsmul(input + offset, 1, &(*gain).now, output + offset, 1, (vDSP_Length)count);
    }
}


EQFilter* EQCreate(size_t channels, const double coefficients[5]){
    EQFilter* eq = calloc(1, sizeof(EQFilter) + channels * 4 * sizeof(float));
    if(eq == NULL){
        return NULL;
    }
    
    (*eq).setup = vDSP_biquad_CreateSetup(coefficients, 1);
    (*eq).channels = channels;
    return eq;
}

void EQApply(EQFilter* eq, const float* input, float* output, size_t frames){
    // Interleaving audio channels
    vDSP_Stride stride = (vDSP_Stride)(*eq).channels;
    
    for(size_t ch = 0; ch < (*eq).channels; ch++){
        vDSP_biquad((*eq).setup, (*eq).delay[ch], input+ch, stride, output+ch, stride, (vDSP_Length)frames);
    }
}

void EQReset(EQFilter* eq){
    // Delayed data needs dumping when seek operation if performed.
    memset((*eq).delay, 0, (*eq).channels * 4 * sizeof(float));
}

void EQDestroy(EQFilter* eq){
    if(eq == NULL){
        return;
    }
    
    vDSP_biquad_DestroySetup((*eq).setup);
    free(eq);       // Corresponding to calloc.
}

DSPLevel DSPMeasure(const float* samples, size_t sampleCount){
    DSPLevel level = {0};
    
    if(sampleCount == 0){
        return level;
    }
    
    vDSP_Length count = (vDSP_Length)sampleCount;   // Convert
    vDSP_maxmgv(samples, 1, &level.peak, count);
    vDSP_rmsqv(samples, 1, &level.rms, count);
    return level;
}

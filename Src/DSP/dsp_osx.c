#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#pragma clang diagnostic ignored "-Wmacro-redefined"

#pragma clang diagnostic pop

#include <Accelerate/Accelerate.h>
#include "dsp.h"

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

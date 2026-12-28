#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#pragma clang diagnostic ignored "-Wmacro-redefined"

#pragma clang diagnostic pop

#include <Accelerate/Accelerate.h>
#include "dsp.h"

void DSPGain(const float* input, float* output, size_t frames, size_t channels, Smooth* gain){
    size_t count = frames * channels;
    
    vDSP_vsmul(input, 1, &(*gain).now, output, 1, (vDSP_Length)count);
}

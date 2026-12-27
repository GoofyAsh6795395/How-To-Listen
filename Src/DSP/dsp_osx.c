#include <Accelerate/Accelerate.h>
#include "dsp.h"

void DSPGain(const float* input, float* output, size_t count, float gain){
    vDSP_vsmul(input, 1, &gain, output, 1, (vDSP_Length)count);
}

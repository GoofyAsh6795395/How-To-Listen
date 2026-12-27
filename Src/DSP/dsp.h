#ifndef DSP_H
#define DSP_H

#include <stddef.h>

// Linear gain, convert to dB once before execution
void DSPGain(const float* input, float* output, size_t count, float gain);

#endif

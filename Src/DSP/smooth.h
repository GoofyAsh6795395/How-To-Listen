#ifndef SMOOTH_H
#define SMOOTH_H

#include <stddef.h>

typedef struct{
    float now;
    float target;
    size_t remaining;
} Smooth;               // Control the effect of smoothing

typedef struct{
    // Partial state
    float start;
    float step;         // Gradient
    size_t frames;      // Transition length
} SmoothSegment;


static inline void SmoothSetTarget(Smooth* s, float target, size_t frames){
    // *s is an structed output parameter
    // Trigged by every callback
    if(frames == 0){
        // Switch immediately in this case, compound literal
        *s = (Smooth){.now = target, .target = target, .remaining = 0};
        return;
    }
    
    if((*s).target == target){
        // Trig by once
        return;
    }
    
    (*s).target = target;
    (*s).remaining = frames;
}

static inline void SmoothSegment SmoothStart(Smooth* s, size_t frames){
    SmoothSegment segment = {.start = (*s).now, .step = 0.0f, .franes = 0};   // Default
    
    if((*s).remaining == 0 || frames == 0){
        return segment;
    }
    
    segment.frames = frames < (*s).remaining ? frames : (*s).remaining;
    segment.step = ((*s).target - (*s).now) / (float)(*s).remaining;    // Calculate step
    
    (*s).remaining -= segment.frames;
    
    if((*s).remaining == 0){
        (*s).now = (*s).target;
    }else{
        (*s).now += segment.step * (float)segment.frames;
    }
    return segment;
}

#endif

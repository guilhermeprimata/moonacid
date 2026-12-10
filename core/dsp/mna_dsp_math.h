#ifndef MNA_DSP_MATH_H
#define MNA_DSP_MATH_H

#include <math.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MNA_PI     3.14159265358979323846f
#define MNA_TWO_PI 6.28318530717958647692f

static inline float mna_flush_denormal(float x)
{
    return (x > -1e-18f && x < 1e-18f) ? 0.0f : x;
}

static inline float mna_clampf(float x, float lo, float hi)
{
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

static inline float mna_lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

/* Fast rational tanh approximation accurate in [-3, 3] */
static inline float mna_fast_tanhf(float x)
{
    if (x < -3.0f) return -1.0f;
    if (x > 3.0f)  return 1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float mna_midi_to_hz(float midi_note)
{
    return 440.0f * powf(2.0f, (midi_note - 69.0f) / 12.0f);
}

/* Safe noinline Q31 multiply helper to avoid pi32v2 64-bit-mul/16-bit-load hazard */
int32_t mna_mul_q31_noinline(int32_t a, int32_t b);

#ifdef __cplusplus
}
#endif

#endif /* MNA_DSP_MATH_H */

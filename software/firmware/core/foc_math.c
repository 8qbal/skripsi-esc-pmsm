#include "foc_math.h"

/* Reduksi ke [-pi/4, pi/4] lalu deret Taylor. Error < 1e-5 dan waktunya tetap. */
sincos_t fast_sincos(float x)
{
    float k = floorf(x * (2.0f / PI_F) + 0.5f);
    float r = x - k * (PI_F / 2.0f);
    float r2 = r * r;
    float s = r * (1.0f - r2 * (1.0f / 6.0f - r2 * (1.0f / 120.0f - r2 / 5040.0f)));
    float c = 1.0f - r2 * (0.5f - r2 * (1.0f / 24.0f - r2 / 720.0f));

    switch ((int)k & 3) {
    case 0:  return (sincos_t){ s, c };
    case 1:  return (sincos_t){ c, -s };
    case 2:  return (sincos_t){ -s, -c };
    default: return (sincos_t){ -c, s };
    }
}

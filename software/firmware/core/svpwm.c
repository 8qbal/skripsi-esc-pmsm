#include "svpwm.h"

void svpwm(ab_t v, float vdc, float duty[3])
{
    /* Inverse Clarke. */
    float va = v.alpha;
    float vb = -0.5f * v.alpha + 0.5f * SQRT3_F * v.beta;
    float vc = -0.5f * v.alpha - 0.5f * SQRT3_F * v.beta;

    float hi = fmaxf(va, fmaxf(vb, vc));
    float lo = fminf(va, fminf(vb, vc));
    float mid = 0.5f * (hi + lo);
    float inv = vdc > 1.0f ? 1.0f / vdc : 0.0f;

    duty[0] = clampf(0.5f + (va - mid) * inv, 0.0f, 1.0f);
    duty[1] = clampf(0.5f + (vb - mid) * inv, 0.0f, 1.0f);
    duty[2] = clampf(0.5f + (vc - mid) * inv, 0.0f, 1.0f);
}

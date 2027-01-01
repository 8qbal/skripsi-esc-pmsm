/* Pengendali PI dengan pembatas keluaran dan anti-windup (integrator di-clamp). */
#ifndef PI_H
#define PI_H

#include "foc_math.h"

typedef struct { float kp, ki, integ; } pi_ctrl_t;

static inline void pi_reset(pi_ctrl_t *c) { c->integ = 0.0f; }

static inline float pi_run(pi_ctrl_t *c, float err, float dt, float lo, float hi)
{
    c->integ = clampf(c->integ + c->ki * err * dt, lo, hi);
    return clampf(c->kp * err + c->integ, lo, hi);
}

#endif

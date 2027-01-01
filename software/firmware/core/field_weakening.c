#include "field_weakening.h"

void fw_reset(field_weakening_t *f)
{
    pi_reset(&f->pi);
    f->v_filt = 0.0f;
    f->id_ref = 0.0f;
}

void fw_filter_voltage(field_weakening_t *f, dq_t v, float coeff)
{
    f->v_filt += coeff * (sqrtf(v.d * v.d + v.q * v.q) - f->v_filt);
}

float fw_run(field_weakening_t *f, float vdc, float slew_a_per_s, float dt)
{
    float target = 0.0f;

    if (f->enabled) {
        float dv = f->k_v * vdc / SQRT3_F - f->v_filt;
        target = pi_run(&f->pi, dv, dt, -f->id_max, 0.0f);
    } else {
        pi_reset(&f->pi);
    }
    f->id_ref = slewf(f->id_ref, target, slew_a_per_s * dt);
    return f->id_ref;
}

float fw_iq_limit(float i_max, float id_ref)
{
    return sqrtf(fmaxf(i_max * i_max - id_ref * id_ref, 0.0f));
}

float fw_speed_limit(float v_safe, float lambda)
{
    return v_safe / (SQRT3_F * lambda);
}

#include "current_ctrl.h"

void current_ctrl_tune(current_ctrl_t *c, float r, float ld, float lq, float alpha_c)
{
    c->d.kp = alpha_c * ld;
    c->q.kp = alpha_c * lq;
    c->d.ki = alpha_c * r;
    c->q.ki = alpha_c * r;
}

void current_ctrl_reset(current_ctrl_t *c)
{
    pi_reset(&c->d);
    pi_reset(&c->q);
}

dq_t current_ctrl_run(current_ctrl_t *c, dq_t ref, dq_t meas, float v_max, float dt)
{
    dq_t v;

    v.d = pi_run(&c->d, ref.d - meas.d, dt, -v_max, v_max);
    float vq_max = sqrtf(fmaxf(v_max * v_max - v.d * v.d, 0.0f));
    v.q = pi_run(&c->q, ref.q - meas.q, dt, -vq_max, vq_max);
    return v;
}
